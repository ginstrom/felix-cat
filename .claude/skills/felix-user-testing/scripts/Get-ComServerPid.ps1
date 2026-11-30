<#
.SYNOPSIS
  Dot-source this to get Get-ComServerPid and Test-ComServerPid, which check the process behind a COM reference.
.DESCRIPTION
  PowerPoint's HWND can't be read from PowerShell. Get-ComServerPid marshals the
  reference, reads the process ID from its IPID, and releases the marshalled
  data. It calls no method of the Office app, so use it before any other COM
  call. It returns -1 for a non-standard reference.

  Limit, not verified: the IPID has room for only 16 bits of the ID. Microsoft's
  MS-DCOM specification describes the marshalled data (OBJREF) but doesn't say
  that an IPID contains a process ID, so this relies on how Windows behaves now,
  not on a documented rule. Windows can use IDs above 65535, and what it stores
  for them isn't documented. Test-ComServerPid therefore returns false for
  65535 and above, for -1, and for any other mismatch: it can reject your own
  process, but it never compares only part of an ID. Also check that only one
  host is running. If the test returns false, release the reference and throw.
.EXAMPLE
  . .\Get-ComServerPid.ps1
  $app = [Runtime.InteropServices.Marshal]::GetActiveObject('PowerPoint.Application')
  if (-not (Test-ComServerPid (Get-ComServerPid $app) $mine)) { throw 'not my PowerPoint, or it can''t be checked' }
#>
if (-not ('QASrv' -as [type])) { Add-Type -TypeDefinition @'
using System; using System.Runtime.InteropServices; using System.Runtime.InteropServices.ComTypes;
public static class QASrv {
 [DllImport("ole32.dll")] static extern int CreateStreamOnHGlobal(IntPtr h, bool del, out IStream s);
 [DllImport("ole32.dll")] static extern int CoMarshalInterface(IStream s, ref Guid iid, IntPtr unk, uint ctx, IntPtr p, uint flags);
 [DllImport("ole32.dll")] static extern int CoReleaseMarshalData(IStream s);
 public static int Pid(object o){
  IntPtr u=Marshal.GetIUnknownForObject(o); IStream s=null;
  try { Guid iid=new Guid("00000000-0000-0000-C000-000000000046");
   int hr=CreateStreamOnHGlobal(IntPtr.Zero,true,out s); if(hr!=0) Marshal.ThrowExceptionForHR(hr);
   hr=CoMarshalInterface(s,ref iid,u,0,IntPtr.Zero,0); if(hr!=0) Marshal.ThrowExceptionForHR(hr);
   byte[] b=new byte[64]; s.Seek(0,0,IntPtr.Zero); s.Read(b,64,IntPtr.Zero);
   s.Seek(0,0,IntPtr.Zero); CoReleaseMarshalData(s);
   if(BitConverter.ToUInt32(b,0)!=0x574F454D || BitConverter.ToUInt32(b,4)!=1) return -1;
   return BitConverter.ToUInt16(b,52);
  } finally { if(s!=null) Marshal.ReleaseComObject(s); Marshal.Release(u); } } }
'@ }
function Get-ComServerPid([object]$ComObject) { [QASrv]::Pid($ComObject) }
function Test-ComServerPid([int]$Found, [int]$Expected) { $Expected -gt 0 -and $Expected -lt 65535 -and $Found -eq $Expected }
