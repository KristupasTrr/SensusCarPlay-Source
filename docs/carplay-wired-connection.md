# Factory wired CarPlay: discovery and connection (static-analysis notes)

These are reference notes on how the **factory** Sensus CarPlay receiver discovers and connects to an iPhone over the wired (USB) link, derived entirely from **static analysis** of the factory binaries (`DipoClient.dll`, `DiPO.exe`, `DiPOAdapter.dll`) — symbol names, log-format strings, and the source-file paths left in the images. No car files, no packet captures, no runtime data from any vehicle are included here. The intent is interop reference for the open receiver.

## Scope and build coverage

The discovery/connection core lives in `DipoClient.dll`, which is the Apple AccessorySDK-derived AirPlay/CarPlay receiver (the binary carries `..\CommunicationPlugin\Sources\AirPlayReceiverServer.c` and related paths).

A useful result for multi-build support: **`DipoClient.dll` is byte-for-byte identical across DiPO builds.** Comparing the `4971fd1f` reference against the `0f5d5c05` binaries (shared by @zengchao0215 in #30), `DipoClient.dll` has the same SHA-256 on both. `DiPO.exe` itself differs between those builds, but only in a small (~512-byte) version/patch region — its CarPlay-relevant strings (`notifyRouteGuideStatus`, `notifyInfoSourceInterrupt`, the `NIPod*` symbols) are identical. So the **CarPlay connection behaviour does not change between builds**; what varies is the `DiPO.exe` image that a checksum-based gate (`quiet.h`) keys on. Adding a new build to that gate is therefore low-risk from a CarPlay-behaviour standpoint — it does not imply a different receiver path.

## The discovery / connection pipeline

The control channel is established client-side by the receiver, in this order (names are the binary's own):

1. **Browse** the control service `_carplay-ctrl._tcp` → `BrowseCallback: event=%s, info=%@`.
2. **Select** among candidates — `_CarPlayControllerCopyBestService` logs `Controller [..] found best Service [..] from:` and factors reachability (`reachable`, `Destination Unreachable`, `preferredLatency`).
3. **SRV** — `_AsyncConnection_StartSRVQuery` issues the SRV lookup via `DNSServiceQueryRecord` (not the monolithic `DNSServiceResolve`) → `SRV resolved %s -> %s port %d, If %u, Flags 0x%X, TTL %u`.
4. **Address** — `_AsyncConnection_StartDNSResolve` → `DNSServiceGetAddrInfo` → `Resolved %s -> %##a, Flags 0x%X, If %u, TTL %u`.
5. **Connect** — the resolved `CarPlayBonjourService [..] resolved to: host port interfaceNdx` drives a `CarPlayControlClient`; `_CarPlayControlClientConnect` → `_AsyncConnection_StartConnect{Now,Delayed}` → `_AsyncConnection_Complete`, logging `Connected to %##a (Reach=.. SRV=.. DNS=.. Connect=.. Total=.. ms)`.

The receiver also runs an inbound `AirPlayReceiverServer` (`Listening on port %d`, `Accepted connection from %##a to %##a`, with `getpeername`/`accept`/`listen`) for the AirPlay media side. Note: this inbound server is a **separate** subsystem — the control channel above is driven by the Bonjour resolve, not by the inbound socket's peer address.

Each stage carries the interface index (`If %u`); the factory binds and logs an interface per service (`CarPlayBonjourService [..] resolved to: .. interfaceNdx: %lu`). There is no observed normalisation of the interface index between queries; the receiver enumerates local adapters via `GetAdaptersAddresses`.

## DNS-SD error-code reference

Failures on this path surface as standard `dns_sd.h` codes (the binary itself carries `kDNSServiceErr_BadInterfaceIndex` and `kDNSServiceErr_Timeout`, confirming the mDNSResponder error family):

| Code | Meaning |
|---|---|
| −65540 | `kDNSServiceErr_BadParam` |
| −65552 | `kDNSServiceErr_BadInterfaceIndex` |
| −65554 | `kDNSServiceErr_NoSuchRecord` |

A `NoSuchRecord` on the SRV/address step means the instance was browsable but its SRV/address record did not resolve — i.e. the failure is at record resolution, not at service discovery.

## What this does not cover

These notes describe the factory receiver's structure, not why any particular phone/car session succeeds or fails — that depends on runtime record publication and link state, which static analysis of the binary cannot show. Connection-reliability observations from real sessions are tracked in the relevant issues, not here.

---
*Static analysis only. No vehicle files, keys, or personal data. Binaries referenced were compared locally and are not redistributed.*
