<#
.SYNOPSIS
  Print a window's controls as the native Windows UI Automation client sees them: type, name, label, ID, class, access key.
.DESCRIPTION
  Read-only: sends no input and doesn't change focus. Controls that normally need a name but have none are marked "<-- NO NAME".
  Use this, not System.Windows.Automation, to check accessible names. The .NET client returned Pane for every Felix dialog control.
  Get the handle from Set-QAWindow.ps1 -List. It calls the Windows API through a small COM interop.
.EXAMPLE
  Get-QAUia.ps1 -Handle 790850 -Label 'Preferences, Memory page'
#>
param([Parameter(Mandatory)][ValidateScript({ $_ -ne 0 })][long]$Handle, [string]$Label)
$ErrorActionPreference = 'Stop'
# UI Automation IDs used below: 30003 ControlType, 30005 Name, 30007 AccessKey,
# 30009 IsKeyboardFocusable, 30011 AutomationId, 30012 ClassName and
# 30018 LabeledBy. FindAll(4, ...) means TreeScope_Descendants. The $ct table
# gives the names of the control types (50000 = Button and so on).
if (-not ('NativeUia' -as [type])) { Add-Type @"
using System; using System.Runtime.InteropServices; using System.Text;
[ComImport, Guid("30cbe57d-d9d0-452a-ab13-7ac5ac4825ee"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)]
public interface IUia {
 void s0(); void s1(); void s2();
 [return: MarshalAs(UnmanagedType.Interface)] IUiaEl ElementFromHandle(IntPtr hwnd);
 void s4(); void s5(); void s6(); void s7(); void s8(); void s9(); void s10(); void s11(); void s12(); void s13(); void s14(); void s15(); void s16(); void s17();
 [return: MarshalAs(UnmanagedType.IUnknown)] object CreateTrueCondition();
}
[ComImport, Guid("d22108aa-8ac5-49a5-837b-37bbb3d7591e"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)]
public interface IUiaEl {
 void s0(); void s1(); void s2();
 [return: MarshalAs(UnmanagedType.Interface)] IUiaArr FindAll(int scope, [MarshalAs(UnmanagedType.IUnknown)] object cond);
 void s4(); void s5(); void s6();
 [return: MarshalAs(UnmanagedType.Struct)] object GetCurrentPropertyValue(int id);
}
[ComImport, Guid("14314595-b4bc-4055-95f2-58f2e42c9855"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)]
public interface IUiaArr { int get_Length(); [return: MarshalAs(UnmanagedType.Interface)] IUiaEl GetElement(int i); }
public static class NativeUia {
 static string P(IUiaEl e, int id) { try { object o = e.GetCurrentPropertyValue(id); return o == null ? "" : o.ToString(); } catch (Exception x) { return "ERR:" + x.Message; } }
 public static string Dump(long h) {
  var u = (IUia)Activator.CreateInstance(Type.GetTypeFromCLSID(new Guid("ff48dba4-60ef-4201-aa87-54103eef594e")));
  var root = u.ElementFromHandle(new IntPtr(h));
  var arr = root.FindAll(4, u.CreateTrueCondition());
  var sb = new StringBuilder(); int n = arr.get_Length();
  sb.AppendLine("descendants " + n);
  for (int i = 0; i < n; i++) { var e = arr.GetElement(i); string ct = P(e,30003), nm = P(e,30005);
   string lab = ""; try { var l = e.GetCurrentPropertyValue(30018) as IUiaEl; if (l != null) lab = P(l,30005); } catch {}
   sb.AppendLine(ct + "|" + nm.Replace("\r"," ").Replace("\n"," ") + "|lab=" + lab + "|" + P(e,30011) + "|" + P(e,30012) + "|key=" + P(e,30007) + "|foc=" + P(e,30009)); }
  return sb.ToString(); }
}
"@ }
$ct = @{50000='Button';50002='CheckBox';50003='ComboBox';50004='Edit';50005='Hyperlink';50007='ListItem';50008='List';50013='RadioButton';50015='Slider';50016='Spinner';50018='Tab';50019='TabItem';50020='Text';50026='Group';50030='Document';50033='Pane';50032='Window';50011='MenuItem';50021='ToolBar';50037='TitleBar';50014='ScrollBar';50010='MenuBar';50017='StatusBar';50025='Custom';50006='Image';50036='Table'}
"### $Label"
foreach ($row in ([NativeUia]::Dump($Handle) -split "`r?`n")) {
  if ($row -notmatch '\|') { if ($row) { $row }; continue }
  $f = $row -split '\|'
  # This isn't a number if the control type couldn't be read (ERR:...).
  $type = 0; [void][int]::TryParse($f[0], [ref]$type)
  $t = if ($ct.ContainsKey($type)) { $ct[$type] } else { $f[0] }
  $flag = if (('Button','CheckBox','ComboBox','Edit','RadioButton','List','Spinner','Document','Hyperlink','Slider' -contains $t) -and [string]::IsNullOrWhiteSpace($f[1])) { '  <-- NO NAME' } else { '' }
  "{0,-11} name='{1}' {2} id={3} class={4} {5} {6}{7}" -f $t, $f[1], $f[2], $f[3], $f[4], $f[5], $f[6], $flag
}
