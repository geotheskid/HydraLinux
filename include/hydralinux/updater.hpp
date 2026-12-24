#pragma once

namespace hydralinux {
// Checks the latest GitHub release and updates the running AppImage when possible.
// Returns true when a newer image was installed and a restart is recommended.
bool auto_update_appimage();
}
