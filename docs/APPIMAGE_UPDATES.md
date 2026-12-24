# AppImage builds and updates

Every successful push to `main` creates a uniquely versioned GitHub Release with:
- `HydraLinux-x86_64.AppImage`
- `SHA256SUMS`

The workflow embeds the corresponding version in the binary. The built-in updater checks GitHub's latest release, downloads the AppImage and checksum, verifies SHA-256, and replaces the installed AppImage with rollback on a failed replacement. Restart HydraLinux after an update to run the new version.

The updater requires network access and write permission to the AppImage's containing directory. It only updates when running as an AppImage; it does not replace a system-installed native executable.

The AppImage is Linux x86_64 and is not a universal package for every CPU architecture or Linux distribution. A release is published only after the build, tests, and packaging steps succeed.
