WARDOGS KIT ROULETTE / FIRST GITHUB RELEASE
Owner repository: https://github.com/HashiraLynx/Wardogs-Kit-Roulette
Release tag: v3.4.0
Release title: Wardogs Kit Roulette v3.4.0
The application UI displays version 3.4 (same release). Downloader version 1.0.

HOW TO PUBLISH
1. Extract this ZIP.
2. Open https://github.com/HashiraLynx/Wardogs-Kit-Roulette/releases/new
   while signed into your owner account.
3. Create the tag v3.4.0 targeting main; title: Wardogs Kit Roulette v3.4.0.
4. Copy the text in RELEASE_NOTES.md into the release notes field.
5. Attach the FOUR files listed below, selecting them individually from the
   extracted folder. DO NOT upload only the outer ZIP; the downloader uses
   the named release assets directly.
     Wardogs_Kit_Roulette.exe
     Wardogs_Release.txt
     Wardogs_Kit_Downloader.exe
     Wardogs_Source_v3.4.0.zip
6. Publish this as a normal release (not a draft or prerelease), marked latest.
7. Open the downloader from the extracted folder and click Check for updates.
   It checks the latest manifest, then downloads the version-specific EXE.
   If the installed app is already the same file, it reports up to date.
   Browse to your existing EXE if it is outside the default installation folder.

FUTURE RELEASES
The tag format is always vMAJOR.MINOR.PATCH, e.g. v3.5.0.
For each new release upload the exact filename Wardogs_Kit_Roulette.exe and
a matching Wardogs_Release.txt manifest. Publish as latest.
The manifest format is:
  WARDOGS_RELEASE_V1
  version=3.5.0
  sha256=<lowercase SHA256 of the actual EXE>
  size=<decimal byte length>
Do not reuse the same tag with different executable contents. Never upload
passwords, API credentials, private config files, or personal information.
Do not store updater or GitHub credentials in the program itself.
The downloader needs no login for public releases.

IMPORTANT
Both binaries are unsigned, not Microsoft-reviewed. The downloader's checksum
checks identify the intended GitHub-hosted bytes; they do not certify safety.
The native Windows GUI and real download/install have not been tested on
a live Windows machine. Do not bypass Defender or SmartScreen detections.
No scripts are required to run the downloader.
