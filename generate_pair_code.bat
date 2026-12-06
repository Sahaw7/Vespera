@echo off
powershell.exe -NoProfile -NonInteractive -Command ^
    "$bytes = [byte[]]::new(4);" ^
    "$random = [System.Security.Cryptography.RandomNumberGenerator]::Create();" ^
    "try { $random.GetBytes($bytes) } finally { $random.Dispose() };" ^
    "'constexpr uint32_t PAIR_CODE = 0x{0:X8};' -f [BitConverter]::ToUInt32($bytes, 0)"
exit /b %errorlevel%
