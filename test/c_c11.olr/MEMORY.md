# c_c11 Showcase — Stand [2026-05-15]

## Ziel
C11 Server (via Unix Socket) und C++ Client über generierten Code aus einer `.thrift`-Datei:
- `thrift --gen c_c11` erzeugt Server-Code (struct alloc/free/read/write + service server/client)
- `thrift --gen cpp` erzeugt C++ Client-Code (Service-Klassen mit TCompactProtocol)

## Erstellte/änderte Dateien

### Generator
- `compiler/cpp/src/thrift/generate/t_c_c11_generator.cc` — Neuer Code-Generator für C11
- `lib/c_c11/` — Vollständige C11 Runtime (protocol, transport, processor)

### .thrift Definition
- `test/c_c11/Showcase.thrift` — Schnittstelle mit EchoService + StatsService
  - Typen: string, list<i32>, list<string>, set<i32>, map<i32,i32>, i64, double, bool, byte, i32, i16, enum, struct

### Generierter Code
- `test/c_c11/gen-c_c11/Showcase.h` — Struct-Typedefs (echo_arg_t, echo_result_t, stats_arg_t, stats_result_t)
- `test/c_c11/gen-c_c11/Showcase.c` — alloc/free/read/write für alle structs + service process functions
- `test/c_c11/gen-cpp/` — C++ Generator-Ausgabe (Showcase_types.h/.cpp, EchoService.h/.cpp, StatsService.h/.cpp)

### Server
- `test/c_c11/showcase/showcase.c` — Server mit:
  - Generierten handler-Funktionen: `echo_service_echo_handler()`, `stats_service_get_stats_handler()`
  - Dual Protocol Bridge: liest von proto_in, schreibt nach proto_out
  - Multiplexed Processor mit generierten service process functions
  - Compact Protocol + Multiplexed Protocol
  - Unix Socket Transport

### Build-System
- `test/c_c11/CMakeLists.txt` — Custom thrift commands, 4 Test-Ziele, showcase subdirectory
- `test/c_c11/showcase/CMakeLists.txt` — Showcase Executable mit generiertem Code

### Tests
- `test/c_c11/src/test_c_c11_basic.c` — Memory transport roundtrips
- `test/c_c11/src/test_c_c11_integration.c` — Client/Server Integration
- `test/c_c11/src/test_c_c11_generated.c` — Generierter Code Roundtrip (ThriftTest)
- `test/c_c11/src/test_c_c11_interop.c` — Binary Protocol Interoperabilität
- `test/c_c11/src/handler_stubs.c` — Stubs für generierte Code-Tests

## Wichtige Fixes
- `lib/c_c11/src/thrift/c_c11/thrift_constants.h`: Compact protocol type codes korrigiert (I16=0x04, I32=0x05, I64=0x06, DOUBLE=0x07)
- Generierte structs verwenden `*_size` Felder statt `*_len`

## Aktueller Build-Status
- **Build**: ERFOLGREICH — Alle Ziele kompilieren ohne Fehler
- **Test `showcase --server --run-client`**: Build erfolgreich, aber flush schlägt beim Client-Test
  - Error: "ERROR: flush failed" — der multiplexed processor gibt THRIFT_STATUS_OK zurück, aber buffered transport flush schlägt fehl
  - Das liegt am dual_protocol: Die generated service process functions verwenden separate read/write operations durch die dual_bridge
  - Der buffered transport flush muss zwischen message cycles erfolgen

## Offene Probleme
1. **Flush-Fehler im Client-Test**: Der `dual_protocol` Bridge-Mechanismus trennt read/write, aber der buffered transport flush muss den underlying transport flushen, nicht das protocol
2. **C++ Client-Linking**: libthrift (C++ Runtime) lässt sich nicht bauen (missing ThriftMacros.cmake), daher muss der C++ Client raw Protocol API verwenden

## Nächste Schritte
1. Flush-Fehler analysieren: buffered_transport_flush muss auf dem raw transport arbeiten, nicht auf dem protocol
2. Client-Test mit Server interoperabel machen
3. C++ Client mit generiertem Code bauen und testen
4. Alle unit tests zum Laufen bringen (test_c_c11_basic, integration, generated, interop)
