<#
.SYNOPSIS
  Pull one dialog (by window handle) to a screen point, above other windows, and print its text.
.DESCRIPTION
  Used for Debug assertion boxes and add-in message boxes that open under an
  always-on-top overlay. SetWindowPos topmost, then not topmost, moves them where
  MoveWindow does not. The output is the text of the dialog's child controls
  (assertion file, line, expression), so the caller can log it. Get the handle
  from Set-QAWindow.ps1 -List. Coordinates are physical pixels.
.EXAMPLE
  Move-QADialog.ps1 -H 1049822 -X 400 -Y 400
#>
param([Parameter(Mandatory)][ValidateScript({ $_ -ne 0 })][long]$H,[int]$X,[int]$Y)
$ErrorActionPreference = 'Stop'
if (-not ('MW' -as [type])) { Add-Type @"
using System; using System.Text; using System.Runtime.InteropServices;
public class MW { [DllImport("user32.dll")] public static extern bool SetWindowPos(IntPtr h, IntPtr a, int x, int y, int cx, int cy, uint f);
[DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
public delegate bool P(IntPtr h, IntPtr l);
[DllImport("user32.dll")] public static extern bool EnumChildWindows(IntPtr p, P f, IntPtr l);
[DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern int GetWindowText(IntPtr h, StringBuilder s, int n);
public static string Texts(IntPtr p){ var sb=new StringBuilder(); EnumChildWindows(p,(h,l)=>{ var t=new StringBuilder(2000); GetWindowText(h,t,2000); if(t.Length>0) sb.AppendLine(t.ToString()); return true;},IntPtr.Zero); return sb.ToString(); } }
"@ }
[MW]::SetProcessDPIAware() | Out-Null
$dialog=[IntPtr]$H
[MW]::SetWindowPos($dialog,[IntPtr](-1),$X,$Y,0,0,0x11) | Out-Null
[MW]::SetWindowPos($dialog,[IntPtr](-2),0,0,0,0,0x13) | Out-Null
[MW]::Texts($dialog)
