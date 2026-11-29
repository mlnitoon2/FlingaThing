# Run after installing the new signed APK. Does not clear storage or uninstall.
param([int]$Launches=3,[int]$Seconds=15)
$ErrorActionPreference='Stop'
$package='com.bigbluebubble.flingathing'
for($i=1;$i -le $Launches;$i++){
    adb shell am force-stop $package
    adb shell am start -W -n "$package/.FlingActivity"
    if($LASTEXITCODE -ne 0){throw "Launch $i failed"}
    Start-Sleep -Seconds 1
    $before=(adb shell pidof $package | Out-String).Trim()
    Start-Sleep -Seconds $Seconds
    $after=(adb shell pidof $package | Out-String).Trim()
    if(!$before -or !$after -or $before -ne $after){
        adb logcat -b crash -d -t 250
        throw "Launch $i did not survive $Seconds seconds"
    }
    Write-Host "Launch $i survived; PID $after"
}
