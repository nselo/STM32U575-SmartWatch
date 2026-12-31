param([string]$Sdk=$env:ANDROID_HOME,[string]$Jdk=$env:JAVA_HOME)
$ErrorActionPreference="Stop"
if(-not $Sdk -or -not $Jdk){throw "Pass -Sdk and -Jdk, or set ANDROID_HOME and JAVA_HOME."}
$env:JAVA_HOME=$Jdk
$bt="$Sdk\build-tools\36.1.0"
$jar="$Sdk\platforms\android-36.1\android.jar"
function Check-Exit { if ($LASTEXITCODE) {throw "Build failed $LASTEXITCODE"} }
Set-Location $PSScriptRoot
New-Item -Type Directory -Force build | Out-Null
$out=New-Item -Type Directory -Path ("build\"+[guid]::NewGuid())
& "$Jdk\bin\javac.exe" -encoding UTF-8 -source 8 -target 8 -classpath $jar -d $out Main.java
Check-Exit
& "$Jdk\bin\jar.exe" cf "$out\app.jar" -C $out edu
Check-Exit
& "$bt\d8.bat" --lib $jar --min-api 23 --output "$out" "$out\app.jar"
Check-Exit
& "$bt\aapt2.exe" link -o "$out\app.apk" -I $jar --manifest AndroidManifest.xml
Check-Exit
& "$Jdk\bin\jar.exe" uf "$out\app.apk" -C $out classes.dex
Check-Exit
& "$bt\zipalign.exe" -f 4 "$out\app.apk" "$out\aligned.apk"
Check-Exit
$key="$env:USERPROFILE\.android\group5-local.jks"
New-Item -Type Directory -Force "$env:USERPROFILE\.android"|Out-Null
if(!(Test-Path $key)){
    & "$Jdk\bin\keytool.exe" -genkeypair -keystore $key -alias demo -keyalg RSA -validity 3650 -dname "CN=Group5 Demo"
    Check-Exit
}
& "$bt\apksigner.bat" sign --ks $key --out build\Group5.apk "$out\aligned.apk"
Check-Exit
& "$bt\apksigner.bat" verify --verbose build\Group5.apk
Check-Exit
