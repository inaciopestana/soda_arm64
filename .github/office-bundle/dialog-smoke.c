/* Prova da janela de arquivos: uma pasta de nuvem de mentira (que se comporta como a WXPNSE.DLL) e uma pasta local. */
#define COBJMACROS
#define INITGUID
#include <windows.h>
#include <initguid.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <shlwapi.h>
#include <commctrl.h>
#include <stdio.h>
#define P(...) do{ printf(__VA_ARGS__); fflush(stdout);}while(0)
DEFINE_GUID(CLSID_Prova,0x5b0c3a11,0x7a52,0x4d0e,0x9c,0x11,0x21,0x08,0x5e,0x7a,0x20,0x26);
DEFINE_GUID(FMT_St,0xb725f130,0x47ef,0x101a,0xa5,0xf1,0x02,0x60,0x8c,0x9e,0xeb,0xac);
#define RAIZ L"https://prova.invalid/x"
#define MARCA 0x4150
#include <pshpack1.h>
typedef struct { USHORT cb, marca; BYTE dir; WCHAR nome[40]; USHORT fim; } ITEM;
#include <poppack.h>
typedef struct { const WCHAR *pasta, *nome; int dir; } ARQ;
static const ARQ arqs[]={{RAIZ,L"Sub",1},{RAIZ,L"Ata.docx",0},{RAIZ,L"Foto.jpg",0},{RAIZ L"/Sub",L"Tese.docx",0},{0}};
static ITEMIDLIST *item(const WCHAR*n,int dir){ ITEM*i=CoTaskMemAlloc(sizeof*i); memset(i,0,sizeof*i); i->cb=FIELD_OFFSET(ITEM,fim); i->marca=MARCA; i->dir=dir; lstrcpynW(i->nome,n,40); return (ITEMIDLIST*)i; }
static const ITEM*ver(LPCITEMIDLIST p){ const ITEM*i=(const ITEM*)p; return i&&i->cb==FIELD_OFFSET(ITEM,fim)&&i->marca==MARCA?i:NULL; }

typedef struct { IShellFolder2 a; IPersistFolder2 b; LONG ref; LPITEMIDLIST pidl; WCHAR url[300]; } PASTA;
typedef struct { IEnumIDList a; LONG ref; int i; WCHAR url[300]; } LISTA;
static HRESULT nova(PASTA**o);
#define DE(p) CONTAINING_RECORD(p,PASTA,b)
static HRESULT WINAPI l_qi(IEnumIDList*t,REFIID r,void**o){ *o=t; t->lpVtbl->AddRef(t); return S_OK; }
static ULONG WINAPI l_add(IEnumIDList*t){ return InterlockedIncrement(&((LISTA*)t)->ref); }
static ULONG WINAPI l_rel(IEnumIDList*t){ LONG r=InterlockedDecrement(&((LISTA*)t)->ref); if(!r) free(t); return r; }
static HRESULT WINAPI l_next(IEnumIDList*t,ULONG n,LPITEMIDLIST*o,ULONG*f){ LISTA*l=(LISTA*)t; ULONG k=0; for(;k<n&&arqs[l->i].nome;l->i++) if(!lstrcmpiW(arqs[l->i].pasta,l->url)) o[k++]=item(arqs[l->i].nome,arqs[l->i].dir); if(f)*f=k; return k==n?S_OK:S_FALSE; }
static HRESULT WINAPI l_skip(IEnumIDList*t,ULONG n){ return E_NOTIMPL; }
static HRESULT WINAPI l_reset(IEnumIDList*t){ ((LISTA*)t)->i=0; return S_OK; }
static HRESULT WINAPI l_clone(IEnumIDList*t,IEnumIDList**o){ return E_NOTIMPL; }
static IEnumIDListVtbl lv={l_qi,l_add,l_rel,l_next,l_skip,l_reset,l_clone};

static HRESULT WINAPI f_qi(IShellFolder2*t,REFIID r,void**o){ PASTA*p=(PASTA*)t; *o=NULL;
  if(IsEqualIID(r,&IID_IUnknown)||IsEqualIID(r,&IID_IShellFolder)||IsEqualIID(r,&IID_IShellFolder2)) *o=&p->a;
  else if(IsEqualIID(r,&IID_IPersist)||IsEqualIID(r,&IID_IPersistFolder)||IsEqualIID(r,&IID_IPersistFolder2)) *o=&p->b;
  if(!*o) return E_NOINTERFACE; InterlockedIncrement(&p->ref); return S_OK; }
static ULONG WINAPI f_add(IShellFolder2*t){ return InterlockedIncrement(&((PASTA*)t)->ref); }
static ULONG WINAPI f_rel(IShellFolder2*t){ PASTA*p=(PASTA*)t; LONG r=InterlockedDecrement(&p->ref); if(!r){ ILFree(p->pidl); free(p);} return r; }
static HRESULT WINAPI f_parse(IShellFolder2*t,HWND h,IBindCtx*b,LPWSTR n,ULONG*e,LPITEMIDLIST*o,ULONG*at){ PASTA*p=(PASTA*)t; WCHAR u[600]; const ARQ*a; BIND_OPTS op={sizeof op}; int dir=-1; WCHAR*q;
  *o=NULL; if(at)*at=0; if(!wcsncmp(n,L"https:",6)){ if(wcsncmp(n,RAIZ,lstrlenW(RAIZ))) return E_INVALIDARG; if(p->url[0]) return E_INVALIDARG; *o=item(L"x",1); return S_OK; }
  wsprintfW(u,L"%s/%s",p->url,n); for(a=arqs;a->nome;a++) if(!lstrcmpiW(a->pasta,p->url)&&!lstrcmpiW(a->nome,n)) dir=a->dir;
  if(dir<0){ if(b) IBindCtx_GetBindOptions(b,&op); if(!b||!(op.grfMode&STGM_CREATE)) return HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND); dir=0; }
  *o=item(n,dir); return S_OK; }
static HRESULT WINAPI f_enum(IShellFolder2*t,HWND h,SHCONTF f,IEnumIDList**o){ LISTA*l=calloc(1,sizeof*l); l->a.lpVtbl=&lv; l->ref=1; lstrcpyW(l->url,((PASTA*)t)->url); *o=&l->a; return S_OK; }
static HRESULT WINAPI f_bind(IShellFolder2*t,LPCITEMIDLIST i,LPBC b,REFIID r,void**o){ PASTA*p=(PASTA*)t,*n; const ITEM*x=ver(i); LPITEMIDLIST um; HRESULT hr; *o=NULL; if(!x||!x->dir) return E_INVALIDARG;
  nova(&n); if(p->url[0]) wsprintfW(n->url,L"%s/%s",p->url,x->nome); else lstrcpyW(n->url,RAIZ); um=ILCloneFirst(i); n->pidl=ILCombine(p->pidl,um); ILFree(um);
  i=ILGetNext(i); if(i&&i->mkid.cb) hr=f_bind(&n->a,i,b,r,o); else hr=f_qi(&n->a,r,o); f_rel(&n->a); return hr; }
static HRESULT WINAPI f_store(IShellFolder2*t,LPCITEMIDLIST i,LPBC b,REFIID r,void**o){ return E_NOTIMPL; }
static HRESULT WINAPI f_cmp(IShellFolder2*t,LPARAM l,LPCITEMIDLIST a,LPCITEMIDLIST b){ const ITEM*x=ver(a),*y=ver(b); int d; if(!x||!y) return E_INVALIDARG; d=y->dir-x->dir; if(!d) d=lstrcmpiW(x->nome,y->nome); return MAKE_HRESULT(0,0,(USHORT)(short)(d<0?-1:d>0)); }
static HRESULT WINAPI f_view(IShellFolder2*t,HWND h,REFIID r,void**o){ SFV_CREATE c={sizeof c}; *o=NULL; if(!IsEqualIID(r,&IID_IShellView)) return E_NOINTERFACE; c.pshf=(IShellFolder*)t; return SHCreateShellFolderView(&c,(IShellView**)o); }
static HRESULT WINAPI f_attr(IShellFolder2*t,UINT n,LPCITEMIDLIST*i,SFGAOF*f){ const ITEM*x=n?ver(i[0]):NULL; SFGAOF a=x&&!x->dir?SFGAO_FILESYSTEM|SFGAO_STREAM:SFGAO_FOLDER|SFGAO_FILESYSTEM|SFGAO_HASSUBFOLDER; *f&=a; return S_OK; }
static HRESULT WINAPI f_ui(IShellFolder2*t,HWND h,UINT n,LPCITEMIDLIST*i,REFIID r,UINT*z,void**o){ *o=NULL; return E_NOINTERFACE; }
static HRESULT WINAPI f_nome(IShellFolder2*t,LPCITEMIDLIST i,SHGDNF f,STRRET*s){ PASTA*p=(PASTA*)t; const ITEM*x=ver(i); WCHAR u[600]; if(!x) return E_INVALIDARG;
  if(!(f&SHGDN_INFOLDER)&&(f&SHGDN_FORPARSING)){ if(p->url[0]) wsprintfW(u,L"%s/%s",p->url,x->nome); else lstrcpyW(u,RAIZ); } else lstrcpyW(u,x->nome); s->uType=STRRET_WSTR; return SHStrDupW(u,&s->pOleStr); }
static HRESULT WINAPI f_setnome(IShellFolder2*t,HWND h,LPCITEMIDLIST i,LPCOLESTR n,SHGDNF f,LPITEMIDLIST*o){ return E_NOTIMPL; }
static HRESULT WINAPI f_busca(IShellFolder2*t,GUID*g){ return E_NOTIMPL; }
static HRESULT WINAPI f_ebusca(IShellFolder2*t,IEnumExtraSearch**o){ return E_NOTIMPL; }
static HRESULT WINAPI f_defcol(IShellFolder2*t,DWORD r,ULONG*a,ULONG*b){ *a=*b=0; return S_OK; }
static HRESULT WINAPI f_estcol(IShellFolder2*t,UINT c,SHCOLSTATEF*f){ if(c>2) return E_INVALIDARG; *f=SHCOLSTATE_ONBYDEFAULT; return S_OK; }
static const USHORT cols[]={10,14,12};
static HRESULT WINAPI f_ex(IShellFolder2*t,LPCITEMIDLIST i,const SHCOLUMNID*c,VARIANT*v){ if(!IsEqualGUID(&c->fmtid,&FMT_St)) return E_FAIL; if(c->pid==14){ V_VT(v)=VT_DATE; V_DATE(v)=46379.5; return S_OK; } if(c->pid==12){ V_VT(v)=VT_UI8; V_UI8(v)=8000; return S_OK; } return E_FAIL; }
static HRESULT WINAPI f_det(IShellFolder2*t,LPCITEMIDLIST i,UINT c,SHELLDETAILS*d){ static const WCHAR*n[]={L"Nome",L"Data",L"Tamanho"}; if(i||c>2) return E_FAIL; d->fmt=0; d->cxChar=20; d->str.uType=STRRET_WSTR; return SHStrDupW(n[c],&d->str.pOleStr); }
static HRESULT WINAPI f_map(IShellFolder2*t,UINT c,SHCOLUMNID*s){ if(c>2) return E_INVALIDARG; s->fmtid=FMT_St; s->pid=cols[c]; return S_OK; }
static IShellFolder2Vtbl fv={f_qi,f_add,f_rel,f_parse,f_enum,f_bind,f_store,f_cmp,f_view,f_attr,f_ui,f_nome,f_setnome,f_busca,f_ebusca,f_defcol,f_estcol,f_ex,f_det,f_map};
static HRESULT WINAPI p_qi(IPersistFolder2*t,REFIID r,void**o){ return f_qi(&DE(t)->a,r,o); }
static ULONG WINAPI p_add(IPersistFolder2*t){ return f_add(&DE(t)->a); }
static ULONG WINAPI p_rel(IPersistFolder2*t){ return f_rel(&DE(t)->a); }
static HRESULT WINAPI p_cls(IPersistFolder2*t,CLSID*c){ *c=CLSID_Prova; return S_OK; }
static HRESULT WINAPI p_ini(IPersistFolder2*t,LPCITEMIDLIST i){ PASTA*p=DE(t); ILFree(p->pidl); p->pidl=ILClone(i); return S_OK; }
static HRESULT WINAPI p_cur(IPersistFolder2*t,LPITEMIDLIST*o){ *o=ILClone(DE(t)->pidl); return *o?S_OK:E_FAIL; }
static IPersistFolder2Vtbl pv={p_qi,p_add,p_rel,p_cls,p_ini,p_cur};
static HRESULT nova(PASTA**o){ PASTA*p=calloc(1,sizeof*p); p->a.lpVtbl=&fv; p->b.lpVtbl=&pv; p->ref=1; *o=p; return S_OK; }
static HRESULT WINAPI c_qi(IClassFactory*t,REFIID r,void**o){ *o=t; return S_OK; }
static ULONG WINAPI c_ref(IClassFactory*t){ return 2; }
static HRESULT WINAPI c_new(IClassFactory*t,IUnknown*u,REFIID r,void**o){ PASTA*p; HRESULT hr; nova(&p); hr=f_qi(&p->a,r,o); f_rel(&p->a); return hr; }
static HRESULT WINAPI c_lock(IClassFactory*t,BOOL b){ return S_OK; }
static IClassFactoryVtbl cv={c_qi,c_ref,c_ref,c_new,c_lock}; static IClassFactory fab={&cv};

#define CH L"Software\\Classes\\CLSID\\{5B0C3A11-7A52-4D0E-9C11-21085E7A2026}"
static void registra(int liga){ HKEY k; DWORD a=0xf0040149; if(!liga){ SHDeleteKeyW(HKEY_LOCAL_MACHINE,CH); return; }
  if(!RegCreateKeyW(HKEY_LOCAL_MACHINE,CH L"\\InprocServer32",&k)){ RegSetValueExW(k,NULL,0,REG_SZ,(BYTE*)L"prova.dll",20); RegSetValueExW(k,L"ThreadingModel",0,REG_SZ,(BYTE*)L"Apartment",20); RegCloseKey(k); }
  if(!RegCreateKeyW(HKEY_LOCAL_MACHINE,CH L"\\ShellFolder",&k)){ RegSetValueExW(k,L"Attributes",0,REG_DWORD,(BYTE*)&a,4); RegCloseKey(k); } }
/* robo */
static HWND dlg,lista; static const WCHAR *titulo; static int erros; static const char*parte;
static BOOL CALLBACK topo(HWND h,LPARAM p){ WCHAR c[64]; DWORD pid; GetWindowThreadProcessId(h,&pid); GetWindowTextW(h,c,64); if(pid==GetCurrentProcessId()&&!lstrcmpW(c,titulo)) dlg=h; return TRUE; }
static BOOL CALLBACK acha(HWND h,LPARAM p){ WCHAR c[64]; GetClassNameW(h,c,64); if(!lstrcmpiW(c,L"SysListView32")&&IsWindowVisible(h)) lista=h; return TRUE; }
static void linhas(WCHAR*o){ int i,j,n; WCHAR b[260]; LVITEMW it; o[0]=0; lista=0; EnumChildWindows(dlg,acha,0); if(!lista) return; n=SendMessageW(lista,LVM_GETITEMCOUNT,0,0);
  for(i=0;i<n&&i<8;i++){ for(j=0;j<3;j++){ memset(&it,0,sizeof it); it.iSubItem=j; it.pszText=b; it.cchTextMax=260; b[0]=0; SendMessageW(lista,LVM_GETITEMTEXTW,i,(LPARAM)&it); lstrcatW(o,b); lstrcatW(o,j<2?L"|":L"; "); } } }
static int linha(const WCHAR*nome){ int i,n=SendMessageW(lista,LVM_GETITEMCOUNT,0,0); WCHAR b[260]; LVITEMW it; for(i=0;i<n;i++){ memset(&it,0,sizeof it); it.pszText=b; it.cchTextMax=260; b[0]=0; SendMessageW(lista,LVM_GETITEMTEXTW,i,(LPARAM)&it); if(!lstrcmpiW(b,nome)) return i; } return -1; }
static void diz(const char*q,int ok,const WCHAR*x){ char u[2000]; WideCharToMultiByte(CP_UTF8,0,x,-1,u,2000,0,0); P("%s %s: %s [%s]\n",parte,q,ok?"ok":"FALHOU",u); if(!ok) erros++; }
/* espera a lista mostrar um nome */
static int espera(const char*q,const WCHAR*nome,const WCHAR*sem){ WCHAR t[3000]; int k; for(k=0;k<100;k++){ linhas(t); if(StrStrIW(t,nome)&&!(sem&&StrStrIW(t,sem))) break; Sleep(200); } diz(q,k<100,t); return k<100; }
static void escolhe(const WCHAR*nome,int abre){ int i=linha(nome); LVITEMW it; if(i<0){ diz("achar o item",0,nome); return; } SetFocus(lista); memset(&it,0,sizeof it); it.stateMask=it.state=LVIS_SELECTED|LVIS_FOCUSED; SendMessageW(lista,LVM_SETITEMSTATE,i,(LPARAM)&it); Sleep(300); if(abre){ static NMITEMACTIVATE n; memset(&n,0,sizeof n); n.hdr.hwndFrom=lista; n.hdr.idFrom=GetWindowLongPtrW(lista,GWLP_ID); n.hdr.code=NM_DBLCLK; n.iItem=i; PostMessageW(GetParent(lista),WM_NOTIFY,n.hdr.idFrom,(LPARAM)&n); } }
static void caixa(WCHAR*b){ HWND e=FindWindowExW(dlg,0,L"Edit",NULL); b[0]=0; SendMessageW(e,WM_GETTEXT,300,(LPARAM)b); }
static int nuvem; static WCHAR tmp[300];
static DWORD WINAPI robo(void*p){ WCHAR b[300]; int k; for(k=0;k<300&&!dlg;k++){ Sleep(200); EnumWindows(topo,0); } if(!dlg){ diz("abrir a janela",0,L""); ExitProcess(2); }
  if(!espera("lista",L"Ata.docx|",NULL)){ PostMessageW(dlg,WM_COMMAND,IDCANCEL,0); return 0; }
  if(nuvem){ linhas(b); diz("data e tamanho",StrStrW(b,L"8 KB")!=NULL,b); }
  escolhe(L"Sub",1); espera("entrar na pasta",L"Tese.docx|",L"Ata.docx"); PostMessageW(dlg,WM_COMMAND,203,0); espera("subir",L"Ata.docx|",L"Tese.docx");
  escolhe(L"Ata.docx",0); for(k=0;k<25;k++){ caixa(b); if(!lstrcmpiW(b,L"Ata.docx")) break; Sleep(200); } diz("nome do item escolhido",k<25,b);
  SendMessageW(FindWindowExW(dlg,0,L"Edit",NULL),WM_SETTEXT,0,(LPARAM)L"novo"); PostMessageW(dlg,WM_COMMAND,IDOK,0);
  for(k=0;k<50&&IsWindow(dlg);k++){ HWND m=GetLastActivePopup(dlg); if(m&&m!=dlg&&k>5){ diz("aceitar o nome novo",0,L"apareceu uma pergunta"); PostMessageW(m,WM_CLOSE,0,0); PostMessageW(m,WM_COMMAND,IDNO,0); Sleep(500); break; } Sleep(200); }
  if(IsWindow(dlg)) PostMessageW(dlg,WM_COMMAND,IDCANCEL,0); return 0; }
static DWORD WINAPI vigia(void*p){ Sleep(240000); P("TEMPO ESGOTADO\n"); registra(0); ExitProcess(9); }
static void janela(const WCHAR*onde,const WCHAR*quer){ IFileDialog*d=NULL; IShellItem*it=NULL; LPITEMIDLIST pidl=NULL; HRESULT hr; HANDLE t; WCHAR*s=NULL; COMDLG_FILTERSPEC fs[]={{L"Word",L"*.docx"}}; DWORD o=0;
  dlg=NULL; hr=SHParseDisplayName(onde,NULL,&pidl,0,NULL); if(FAILED(hr)){ char x[60]; wsprintfA(x,"open the folder %08x",(UINT)hr); diz(x,0,onde); return; } SHCreateItemFromIDList(pidl,&IID_IShellItem,(void**)&it);
  hr=CoCreateInstance(&CLSID_FileSaveDialog,NULL,CLSCTX_INPROC_SERVER,&IID_IFileDialog,(void**)&d); if(!d){ diz("criar a janela",0,L""); return; }
  IFileDialog_SetTitle(d,titulo); IFileDialog_SetFileTypes(d,1,fs); IFileDialog_SetFolder(d,it); IFileDialog_SetFileName(d,L"teste"); t=CreateThread(NULL,0,robo,NULL,0,NULL); hr=IFileDialog_Show(d,NULL); WaitForSingleObject(t,INFINITE); IShellItem_Release(it); it=NULL;
  if(hr==S_OK&&IFileDialog_GetResult(d,&it)==S_OK) IShellItem_GetDisplayName(it,(SIGDN)0x8004c000,&s); diz("salvar com nome novo",s&&!lstrcmpiW(s,quer),s?s:L"-"); IFileDialog_Release(d); }
int main(void){ WCHAR u[600],q[600]; HANDLE f; DWORD ck; OleInitialize(NULL); CreateThread(NULL,0,vigia,NULL,0,NULL); registra(1); CoRegisterClassObject(&CLSID_Prova,(IUnknown*)&fab,CLSCTX_INPROC_SERVER,REGCLS_MULTIPLEUSE,&ck);
  GetTempPathW(260,tmp); lstrcatW(tmp,L"prova-janela"); CreateDirectoryW(tmp,0); wsprintfW(u,L"%s\\Sub",tmp); CreateDirectoryW(u,0); wsprintfW(u,L"%s\\Ata.docx",tmp); f=CreateFileW(u,GENERIC_WRITE,0,0,CREATE_ALWAYS,0,0); CloseHandle(f); wsprintfW(u,L"%s\\Sub\\Tese.docx",tmp); f=CreateFileW(u,GENERIC_WRITE,0,0,CREATE_ALWAYS,0,0); CloseHandle(f);
  parte="local"; titulo=L"Test 1 of 2 (do not touch)"; wsprintfW(q,L"%s\\novo.docx",tmp); janela(tmp,q); 
  parte="nuvem"; nuvem=1; titulo=L"Test 2 of 2 (do not touch)"; StringFromGUID2(&CLSID_Prova,q,100); wsprintfW(u,L"::%s\\%s",q,RAIZ); janela(u,RAIZ L"/novo.docx");
  wsprintfW(u,L"%s\\Sub\\Tese.docx",tmp); DeleteFileW(u); wsprintfW(u,L"%s\\Sub",tmp); RemoveDirectoryW(u); wsprintfW(u,L"%s\\Ata.docx",tmp); DeleteFileW(u); RemoveDirectoryW(tmp);
  registra(0); P("END failures=%d\n",erros); ExitProcess(erros?1:0); }
