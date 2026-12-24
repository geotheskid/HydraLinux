# AppImage builds and updates

HydraLinux's GitHub Actions workflow builds a Linux x86_64 AppImage on every
push to `main` and publishes the current build to the GitHub prerelease named
`nightly`. Tagged version releases also receive an AppImage.

The AppImage embeds AppImageUpdate metadata pointing to the `nightly` GitHub
release's zsync file. Users can apply incremental updates with the upstream
AppImageUpdate utility:

```bash
appimageupdatetool ./HydraLinux-x86_64.AppImage
```

This is an AppImage update mechanism, not a silent self-updater built into the
HydraLinux executable. The update tool replaces the AppImage after the user
runs it. Stable tagged releases are separate from the moving nightly channel.

GitHub Actions builds the AppImage in a clean Ubuntu environment and attaches
it to the release. The AppImage is x86_64; it is not a universal package for
every CPU architecture or Linux distribution.
