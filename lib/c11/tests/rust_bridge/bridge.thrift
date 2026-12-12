// SPDX-License-Identifier: Apache-2.0
// Privileged daemon interface: an unprivileged front end (for example an MCP
// server written in Rust) forwards tool calls over a Unix-domain socket to a
// C11 daemon running with higher privileges.
namespace c11 bridge
namespace rs bridge

enum Outcome { COMPLETED = 1, REJECTED = 2 }

struct ToolCall {
  1: required i64 request_id
  2: required string tool
  3: required binary arguments_json
  4: optional map<string, string> metadata
  5: optional list<string> scopes
}

struct ToolResult {
  1: required i64 request_id
  2: required Outcome outcome
  3: required binary content_json
  4: optional i32 exit_code
}

exception PermissionDenied {
  1: required string tool
  2: required string reason
}

service PrivilegedDaemon {
  void ping()
  ToolResult execute(1: required ToolCall call) throws (1: PermissionDenied denied)
  i64 cancelled_count()
  oneway void cancel(1: i64 request_id)
  // Declared but deliberately not installed in the test daemon.
  void shutdown()
}
