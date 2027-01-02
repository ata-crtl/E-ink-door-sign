# Tests
- `sh build.sh`: builds the store, requests and screens for a computer and checks them. Needs g++.
- `python3 page_test.py`: uses the phone page in a browser against that code. Run build.sh first. Needs Playwright.
- `QEMU=/path/to/qemu-system-xtensa sh sim/run.sh`: runs the whole firmware in Espressif's chip simulator. Results are in /tmp/door-sign-sim.log.
