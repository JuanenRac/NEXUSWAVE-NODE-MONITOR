# What this node has from the common base

Settings that are kept, identity and status, signed updates (direct package and GitHub, both off by default) and rollback, copied from NEXUSWAVE-FIRMWARE (`firmware_base.lock`; change them there). The keys and the format are described in `docs/NODE_BASICS.md` of that repository.

The build workflow makes the images of the Waveshare ESP32-P4-ETH without signing them: Ethernet by DHCP or a fixed address, a serial console for the settings and the two ways of updating. There is also a web panel over HTTPS (status, settings, pin map, signed update, a look for a newer release on GitHub at once when `update_github` is on, restart; the address of the broker only on the serial port; no plain HTTP port), off by default and only with a password set on the serial port (`panel password <secret>`, then `set web_panel 1`); no request of it switches RF on. Nothing has been tried on real hardware. Steps to write the board: `docs/FLASHING.md`.

## Simulation from the web panel

The signed-in administrator of the web panel can switch the simulation of the node on and off; it starts off at every start and everything it gives is marked as simulated. `set panel_sim 0` on the serial port or in the panel closes it. Tried on a PC, not on a board.
