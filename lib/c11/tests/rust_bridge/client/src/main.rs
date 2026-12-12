// SPDX-License-Identifier: Apache-2.0
//! Rust side of the C11 interoperability test: an unprivileged front end (for
//! example an MCP server) forwarding tool calls to the C11 daemon over a
//! filesystem Unix-domain socket with the Compact protocol.
//!
//! Usage: c11-bridge-client PATH buffered|framed

mod bridge;

use std::collections::BTreeMap;
use std::os::unix::net::UnixStream;
use std::process::ExitCode;
use std::time::Duration;

use bridge::{Outcome, PermissionDenied, PrivilegedDaemonSyncClient, TPrivilegedDaemonSyncClient, ToolCall};
use thrift::protocol::{TCompactInputProtocol, TCompactOutputProtocol, TInputProtocol, TOutputProtocol};
use thrift::transport::{
    TBufferedReadTransport, TBufferedWriteTransport, TFramedReadTransport, TFramedWriteTransport, TIoChannel,
};
use thrift::{ApplicationErrorKind, Error};

const PATH_ARGUMENT: usize = 1;
const FRAMING_ARGUMENT: usize = 2;
const ARGUMENT_COUNT: usize = 3;
const IO_TIMEOUT: Duration = Duration::from_secs(5);
const LARGE_PAYLOAD_SIZE: usize = 512 * 1024;
const CANCELLED_REQUEST: i64 = 77;
const USER: &str = "jürgen ✓";

type Failure = Box<dyn std::error::Error>;

fn check(condition: bool, message: &str) -> Result<(), Failure> {
    if condition { Ok(()) } else { Err(message.into()) }
}

fn run_calls(client: &mut impl TPrivilegedDaemonSyncClient) -> Result<(), Failure> {
    client.ping()?;

    let metadata = BTreeMap::from([
        ("session".to_owned(), "mcp-1".to_owned()),
        ("user".to_owned(), USER.to_owned()),
    ]);
    let scopes = vec!["status:read".to_owned(), "logs:read".to_owned()];
    let arguments = br#"{"verbose":true}"#.to_vec();
    let call = ToolCall::new(1, "read_status".to_owned(), arguments.clone(), metadata, scopes);
    let result = client.execute(call)?;
    check(result.request_id == 1, "request id not echoed")?;
    check(result.outcome == Outcome::COMPLETED, "unexpected outcome")?;
    check(result.exit_code == Some(0), "unexpected exit code")?;
    let expected = format!("ok:read_status:{USER}:2:{}", arguments.len());
    check(result.content_json == expected.as_bytes(), "daemon did not see all call fields")?;

    let denied = ToolCall::new(2, "format_disk".to_owned(), b"{}".to_vec(), None, None);
    match client.execute(denied) {
        Err(Error::User(error)) => {
            let denied = error
                .downcast_ref::<PermissionDenied>()
                .ok_or("user error is not PermissionDenied")?;
            check(denied.tool == "format_disk", "denied tool not echoed")?;
            check(denied.reason == "tool not allowed", "unexpected denial reason")?;
        }
        other => return Err(format!("expected PermissionDenied, got {other:?}").into()),
    }

    // Every byte value, large enough to span many socket reads and writes.
    let large: Vec<u8> = (0..LARGE_PAYLOAD_SIZE).map(|index| (index % 251) as u8).collect();
    let echo = ToolCall::new(3, "echo_bytes".to_owned(), large.clone(), None, None);
    let result = client.execute(echo)?;
    check(result.request_id == 3 && result.content_json == large, "large payload not echoed intact")?;

    // Oneway, then a regular call proves it was processed in order.
    client.cancel(CANCELLED_REQUEST)?;
    check(client.cancelled_count()? == 1, "oneway cancel not processed")?;

    match client.shutdown() {
        Err(Error::Application(error)) if error.kind == ApplicationErrorKind::InternalError => {}
        other => return Err(format!("expected InternalError application exception, got {other:?}").into()),
    }
    // The connection stays usable after an application exception.
    client.ping()?;
    Ok(())
}

fn run(path: &str, framed: bool) -> Result<(), Failure> {
    let stream = UnixStream::connect(path)?;
    stream.set_read_timeout(Some(IO_TIMEOUT))?;
    stream.set_write_timeout(Some(IO_TIMEOUT))?;
    let (reader, writer) = stream.split()?;
    let (input, output): (Box<dyn TInputProtocol>, Box<dyn TOutputProtocol>) = if framed {
        (
            Box::new(TCompactInputProtocol::new(TFramedReadTransport::new(reader))),
            Box::new(TCompactOutputProtocol::new(TFramedWriteTransport::new(writer))),
        )
    } else {
        (
            Box::new(TCompactInputProtocol::new(TBufferedReadTransport::new(reader))),
            Box::new(TCompactOutputProtocol::new(TBufferedWriteTransport::new(writer))),
        )
    };
    let mut client = PrivilegedDaemonSyncClient::new(input, output);
    run_calls(&mut client)
}

fn main() -> ExitCode {
    let arguments: Vec<String> = std::env::args().collect();
    if arguments.len() != ARGUMENT_COUNT {
        eprintln!("usage: c11-bridge-client PATH buffered|framed");
        return ExitCode::FAILURE;
    }
    let framed = match arguments[FRAMING_ARGUMENT].as_str() {
        "framed" => true,
        "buffered" => false,
        _ => return ExitCode::FAILURE,
    };
    match run(&arguments[PATH_ARGUMENT], framed) {
        Ok(()) => {
            println!("OK");
            ExitCode::SUCCESS
        }
        Err(error) => {
            eprintln!("bridge client failed: {error}");
            ExitCode::FAILURE
        }
    }
}
