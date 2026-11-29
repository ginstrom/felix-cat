# winget manifest for Felix

This folder holds the draft [Windows Package Manager](https://learn.microsoft.com/windows/package-manager/)
manifest for Felix, in the multi-file format that the community repository
[microsoft/winget-pkgs](https://github.com/microsoft/winget-pkgs) requires
(ManifestVersion 1.10.0):

    packaging/winget/manifests/g/Ginstrom/Felix/<version>/
        Ginstrom.Felix.yaml                  version file
        Ginstrom.Felix.installer.yaml        installer URL, hash, silent switches
        Ginstrom.Felix.locale.en-US.yaml     default locale (en-US)
        Ginstrom.Felix.locale.ja-JP.yaml     Japanese description

The package identifier is `Ginstrom.Felix`. **The identifier is permanent once
it is submitted to winget-pkgs**, so be sure before you submit.

Nothing here is submitted automatically, and no workflow touches winget.
Submitting is a manual step for the maintainer.

**On hold until releases are code-signed.** In a local test of the 3.0.1
manifest (clean Windows 11 VM, standard user, winget v1.29.380), validation,
download and hash check passed. Then Microsoft Defender SmartScreen stopped the
unsigned installer with "Windows protected your PC". winget marks its downloads
as coming from the internet, so even `winget install --silent` waits for
someone to choose **More info** and **Run anyway**. The winget-pkgs validation
pipeline installs unattended and would probably fail the same way, and users
would get the same prompt. Submit once releases are signed (see
`docs/CODE_SIGNING_POLICY.md`), and repeat the local test first.

The 3.0.1 manifest has its real `InstallerSha256` (from the published release).
For a new version, the hash is only known once that release exists; set it
(step 2 below) before you validate for submission.

The Japanese text in `Ginstrom.Felix.locale.ja-JP.yaml` is a short draft. Have
a Japanese speaker check the wording before submitting.

## Submitting a version

1. **Publish the release first.** Push the version tag, let the release
   workflow create the draft release, and publish it. The installer URL in the
   manifest must be publicly downloadable.

2. **Set the installer hash.** Open the published release's `SHA256SUMS.txt`
   and copy the 64-character hash on the `Felix_Setup_<version>.exe` line.
   Paste it, in uppercase or lowercase, as `InstallerSha256` in
   `Ginstrom.Felix.installer.yaml`. To compute it yourself instead, download
   the installer and run either of these in PowerShell, and check that it
   matches `SHA256SUMS.txt`:

       Get-FileHash .\Felix_Setup_<version>.exe -Algorithm SHA256
       winget hash .\Felix_Setup_<version>.exe

   For versions after the first one has been merged into winget-pkgs,
   `wingetcreate update Ginstrom.Felix --version <version> --urls <installer URL>`
   computes the hash for you. It only works for a package that already exists
   in winget-pkgs, so it cannot be used for the first submission.

3. **For a later version**, copy the newest version folder to a new folder
   named for the new version, then in all four files set `PackageVersion`. In
   the installer file also set `InstallerUrl` (tag and file name) and
   `InstallerSha256`. In the en-US file set `ReleaseNotesUrl`. The
   `ProductCode` stays the same as long as `AppId` in `setup/FelixSetup.iss`
   does not change.

4. **Validate** from the repository root:

       winget validate --manifest packaging\winget\manifests\g\Ginstrom\Felix\<version>

   It should print `Manifest validation succeeded.`

5. **Test the install yourself** (winget cannot be tested before the release
   exists, and this is why it is a manual step). Local manifest installs are
   disabled by default. Test in a VM that has winget, not on your main PC.
   Windows Sandbox has no winget by default; to use it, run winget-pkgs'
   `Tools\SandboxTest.ps1` (from a clone of your fork), which sets up winget in
   the sandbox and installs from a manifest folder. In the VM, open
   PowerShell **as administrator** and enable local manifests:

       winget settings --enable LocalManifestFiles

   Then install from the manifest folder (it downloads the real installer and
   checks the hash):

       winget install --manifest packaging\winget\manifests\g\Ginstrom\Felix\<version>

   Launch Felix, check that it works, then remove it:

       winget uninstall --id Ginstrom.Felix

   When you are done, turn the setting off again (also as administrator):

       winget settings --disable LocalManifestFiles

6. **Submit by pull request.** Fork `microsoft/winget-pkgs`, copy the version
   folder to the same path in your fork
   (`manifests/g/Ginstrom/Felix/<version>/`), commit, and open a pull request
   titled `New package: Ginstrom.Felix version <version>` (later versions:
   `Update: Ginstrom.Felix to <version>`). Keep the PR to these four manifest
   files only: one package version, no other files. Fill in the PR template.
   Sign the Microsoft Contributor License Agreement yourself when the CLA bot
   asks (a passing validation does not clear it). Watch the PR labels: a
   `Needs-Author-Feedback` label means the PR waits on you and is closed
   after about 8 days of silence. Only a moderator can re-run validation
   (`@wingetbot run`). The scans can flag the installer (Defender or
   SmartScreen); winget-pkgs documents no code-signing requirement, but a
   flagged installer is not accepted until the flag is cleared, e.g. by a
   false-positive submission to Microsoft.

7. **Alternative: `wingetcreate`.** Instead of forking by hand you can use
   [`wingetcreate`](https://github.com/microsoft/winget-create):

       wingetcreate submit packaging\winget\manifests\g\Ginstrom\Felix\<version>

   It needs a GitHub personal access token that you provide yourself, and it
   opens the pull request for you.
