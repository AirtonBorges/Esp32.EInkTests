subst p: C:\Users\airto\.platformio
$action = New-ScheduledTaskAction -Execute "subst.exe" -Argument "p: C:\Users\airto\.platformio"
$trigger = New-ScheduledTaskTrigger -AtLogon -User $env:USERNAME
Register-ScheduledTask -TaskName "PlatformIO_Subst" -Action $action -Trigger $trigger -RunLevel Highest