# MAX valve history (initial implementation)
Build on Debian/Ubuntu: sudo apt install build-essential bison libsqlite3-dev libssl-dev sqlite3 gnuplot-nox
From the repository root run `make` to build both `maxctl` and `maxlogd`, or `make maxlogd` for the daemon alone. Test manually: `./maxlogd CUBE_IP ./history.db 300`.
Install binary with sudo install -m755 maxlogd /usr/local/bin/maxlogd and script with sudo install -m755 src/maxlogd/maxplot /usr/local/bin/maxplot.
Copy maxlogd.conf to /etc/maxlogd.conf, edit CUBE_HOST, copy maxlogd.service to /etc/systemd/system/, then sudo systemctl daemon-reload && sudo systemctl enable --now maxlogd.
Run chart as root for service database (DynamicUser restricts access): sudo maxplot --period 7d --format pdf --output valves.pdf. For local database use MAXLOG_DB=./history.db sh src/maxlogd/maxplot.
UTC Unix timestamps; plots use gnuplot time axis. Device identifiers are RF addresses. Missing polls are not stored as zero. Step plots may bridge gaps. No thermostat settings are written. Initial implementation uses a separate bounded snapshot reader and OpenSSL base64 decoder rather than the legacy unsafe receive parser. Radiator identification uses record length and needs validation against real hardware. Actual temperature, room metadata and combined charts are not yet implemented. No hardware testing performed.
