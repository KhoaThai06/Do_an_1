@echo off
set CSC="C:\Windows\Microsoft.NET\Framework64\v4.0.30319\csc.exe"
if not exist bin mkdir bin
%CSC% /nologo /warn:4 /codepage:65001 /target:winexe /out:bin\MotorControlDashboard.exe /reference:System.dll /reference:System.Drawing.dll /reference:System.Windows.Forms.dll /reference:System.Windows.Forms.DataVisualization.dll Program.cs DuLieuGiamSat.cs QuanLyKetNoiWiFi.cs FormChinh.cs
if %errorlevel% neq 0 (
    echo BIEN DICH THAT BAI!
    exit /b %errorlevel%
)
echo Bien dich thanh cong: bin\MotorControlDashboard.exe
