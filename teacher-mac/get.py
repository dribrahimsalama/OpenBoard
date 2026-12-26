import xml.etree.ElementTree as E, subprocess as sp,concurrent.futures as c,pathlib
def get(args):
 n,v,a=args
 url=f'https://download.qt.io/online/qtsdkrepository/mac_x64/desktop/qt6_693/qt6_693/{n}/{v}{a}'
 file=a.split('-')[0]+'.7z'
 print(file,url,flush=True)
 if sp.call(['curl','-fsSL','--retry','2','--connect-timeout','12',url,'-o',file])==0:
  print(file,pathlib.Path(file).stat().st_size,flush=True)
  sp.call(['bsdtar','xf',file])
jobs=[]
for x in E.parse('qt.xml').findall('PackageUpdate'):
 n=x.findtext('Name')
 if n.endswith('.clang_64') and 'debug' not in n:
  for a in (x.findtext('DownloadableArchives') or '').split(', '):
   if a.split('-')[0] in ['qtbase','qtsvg','qtmultimedia','qt5compat','qttools','qtwebchannel','qtpositioning']:jobs.append((n,x.findtext('Version'),a))
with c.ThreadPoolExecutor(4) as t:list(t.map(get,jobs))
