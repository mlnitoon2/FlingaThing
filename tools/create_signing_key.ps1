# Run locally with a JDK installed. Never commit or share the generated key.
$ErrorActionPreference = 'Stop'
$keytool = (Get-Command keytool -ErrorAction Stop).Source
$dir = Join-Path $HOME 'FlingaThing-signing'
New-Item -ItemType Directory -Force $dir | Out-Null
$key = Join-Path $dir 'flingathing.p12'
if (Test-Path $key) { throw "Signing key already exists: $key. Keep it; do not generate another." }
$password = Read-Host 'Choose a strong keystore password (at least 12 characters)'
if ($password.Length -lt 12) { throw 'Password too short.' }
$env:FLING_SIGNING_SETUP_PASSWORD = $password
try {
    & $keytool -genkeypair -storetype PKCS12 -keystore $key -storepass:env FLING_SIGNING_SETUP_PASSWORD -keypass:env FLING_SIGNING_SETUP_PASSWORD -alias flingathing -keyalg RSA -keysize 3072 -validity 10000 -dname 'CN=Fling a Thing Development'
    if ($LASTEXITCODE -ne 0) { throw 'keytool failed' }
    [Convert]::ToBase64String([IO.File]::ReadAllBytes($key)) | Set-Clipboard
    Write-Host 'Keystore base64 copied to clipboard. Paste it as FLING_KEYSTORE_B64 in repository Actions secrets.'
    Write-Host 'Set FLING_KEYSTORE_PASSWORD to the password you just chose. Back up the key and password privately.'
    Write-Host 'https://github.com/mlnitoon2/FlingaThing/settings/secrets/actions'
} finally {
    Remove-Item Env:FLING_SIGNING_SETUP_PASSWORD -ErrorAction SilentlyContinue
}
