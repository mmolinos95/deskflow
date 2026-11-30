# Two-way mode

Stock Deskflow shares one computer's keyboard and mouse (the server) with the
others (the clients). Two-way mode lets **each computer use its own keyboard and
mouse to control both**: every computer runs a server for its own input and, next
to it, a client of the other computer's server.

```
 Mac                                    Windows PC
 ┌──────────────────────┐               ┌──────────────────────┐
 │ server (Mac input) ──┼── port 24800 ─┼─▶ client             │
 │ client  ◀────────────┼── port 24800 ─┼── server (PC input)  │
 └──────────────────────┘               └──────────────────────┘
```

## Setup (both computers)

Do this on **both** computers, each pointing at the other.

1. Choose **Server** mode in the main window.
2. In the server layout (Configure Server), add the other computer next to this
   one, named exactly as the other computer calls itself (its *computer name*).
   For example, on the Mac put `WHITETOWER` to the left; on the PC put the Mac to
   the right.
3. Open **Settings**, tick **Two-way mode**, and enter the other computer's
   hostname or IP address. Press OK.
4. Start the server. The app also starts a second, background client that
   connects to the other computer's server. Its log lines are prefixed with
   `[two-way]`.
5. The first time, each side asks you to trust the other's TLS fingerprint
   (once for the server, once for the two-way client). Accept both.

Both servers use the same port (24800 by default); they live on different
computers, so they do not clash.

## How it works

- The GUI starts the extra client as a named core instance:
  `deskflow-core client --settings <Deskflow-twoway-client.conf> --instance twoway`.
  `--instance` gives it its own IPC socket and single-instance lock, so it runs
  next to the server's core. Its settings file is a copy of the app's settings
  with the client overrides applied, kept in the same folder so the TLS
  certificate and trusted lists are shared.
- Every input event a client injects is stamped with a marker
  (`kInjectedInputTag`): `dwExtraInfo` on Windows, `kCGEventSourceUserData` on
  macOS. The server on the same computer passes stamped events straight through.
  Without this, the server would swallow the other computer's input while it is
  controlling the other computer, and would bounce the cursor straight back when
  the other computer moves it across the shared edge.

## Known limits (first version)

- **Using both at once:** if both keyboards/mice drive the same computer at the
  same moment, they both move its cursor. Use one at a time; moving the other
  computer's mouse back across the edge hands control back.
- **macOS keys:** in two-way mode the Mac's client posts keys as Quartz events
  (so they can carry the marker) instead of through the HID system. Some input
  methods behave slightly differently with Quartz events.
- **Windows elevated apps:** the two-way client runs as a normal desktop process,
  so it cannot type into windows running as administrator or on the UAC prompt.
- The two-way client only runs while this computer is the server.
