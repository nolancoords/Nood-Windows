# Nood for Windows

    core/          Plain C++20. Clock, rules, domains. No Windows or Qt.
      include/nood/  public headers
      src/           implementation
      tests/         tests with fake clocks
    service/       Windows service prototype
    app/           Qt interface. Asks; never decides.
    installer/     Per-user Windows installer definition

## Run a release build

Install the `NoodSetup.exe` asset from the latest GitHub Release. It installs Nood
for the current Windows user and creates Start menu and desktop shortcuts. The
launcher checks GitHub Releases at startup and offers to install a newer version.
Pull requests to `main` and pushes to `main` build/test the installer and upload
it as a workflow artifact. Pushing a version tag such as `v0.1.0` additionally
publishes it as a GitHub Release.

The hosted authentication API is not deployed yet. Before signing in, edit
`nood.env` in the Nood install directory and set `NOOD_SERVER` to the API base
URL. The app can still be opened to test its UI before the service is available.
For local backend testing, set it to `http://127.0.0.1:8000` and start the
development server separately.

## Mail

The Mail screen reads the 50 newest inbox messages over IMAP (TLS, port 993).
It is read-only: nothing is marked read, moved, deleted or sent. Messages are
shown as plain text, so remote images and scripts are never loaded, and
attachments are not shown.

Connect with an app password from your mail provider, not your normal password.
For Gmail this requires 2-Step Verification. Work and school accounts may not
allow it. Outlook.com accounts need OAuth and are not supported yet. On Windows
the app password is stored in Credential Manager; **Disconnect mail** or signing
out of Nood removes it.

## Build locally

Configure CMake with `NOOD_APP=ON`, Qt 6 Widgets and Network, and
`NOOD_DEV_TOOLS=ON` for local testing. Build the `nood_app`,
`nood_launcher` (output file `nood.exe`), and
`nood_update` targets. The local launcher is built with a default version of
`0.1.0`; a release workflow supplies the version from its Git tag.
