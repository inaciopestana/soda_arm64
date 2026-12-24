/* webservices: an empty optional string is not NULL, and WsReadChars stops at the end of the element */
#include <windows.h>
#include "webservices.h"
#include <stdio.h>
#include <string.h>
static WS_XML_READER *r; static WS_HEAP *h;
static HRESULT abre(const void *p, ULONG n){
  WS_XML_READER_BUFFER_INPUT in; WS_XML_READER_TEXT_ENCODING e; HRESULT hr;
  memset(&in,0,sizeof in); memset(&e,0,sizeof e);
  in.input.inputType=WS_XML_READER_INPUT_TYPE_BUFFER; in.encodedData=(void*)p; in.encodedDataSize=n;
  e.encoding.encodingType=WS_XML_READER_ENCODING_TYPE_TEXT; e.charSet=WS_CHARSET_AUTO;
  hr=WsSetInput(r,&e.encoding,&in.input,0,0,0); if(hr) return hr;
  return WsReadToStartElement(r,0,0,0,0);
}
static const char *u(const WCHAR *w){ static char b[8][256]; static int i; char *s=b[i++&7]; if(!w) return "(nulo)"; WideCharToMultiByte(CP_UTF8,0,w,-1,s,250,0,0); return s; }
static int vazio(void){
  static const char *xs[]={"<t><a>x</a></t>","<t><a></a></t>","<t><a/></t>","<t></t>"}; static const char *quer[]={"x","","","(nulo)"};
  static WS_XML_STRING ns={0,0}, na={1,(BYTE*)"a"}; WS_FIELD_DESCRIPTION f,*fs[1]; WS_STRUCT_DESCRIPTION s; int i, bom=0;
  memset(&f,0,sizeof f); f.mapping=WS_ELEMENT_FIELD_MAPPING; f.localName=&na; f.ns=&ns; f.type=WS_WSZ_TYPE; f.options=WS_FIELD_OPTIONAL; fs[0]=&f;
  memset(&s,0,sizeof s); s.size=sizeof(void*); s.alignment=8; s.fields=fs; s.fieldCount=1;
  for(i=0;i<4;i++){ WCHAR **v=0; HRESULT hr=abre(xs[i],strlen(xs[i])); if(!hr) hr=WsReadType(r,WS_ELEMENT_TYPE_MAPPING,WS_STRUCT_TYPE,&s,WS_READ_REQUIRED_POINTER,h,&v,sizeof v,0);
    int c=!hr&&v&&!strcmp(u(*v),quer[i]); bom+=c; printf("field %d: %s\n",i,c?"right":"WRONG"); }
  printf("empty=%s\n",bom==4?"ok":"failed"); return bom!=4;
}
/* the way Office reads each property of a folder: a large request has to bring the whole text and stop at the end of the element */
static int texto(void){
  static const char *xs[]={"<t>2026.2</t>","<t>a&amp;b</t>","<t>te<!--c-->xt</t>"}; static const char *quer[]={"2026.2","a&b","text"}; int i, bom=0;
  for(i=0;i<3;i++){ WCHAR b[64]={0}; ULONG n=0; const WS_XML_NODE *no=0; HRESULT hr=abre(xs[i],strlen(xs[i])); if(!hr) hr=WsReadStartElement(r,0); if(!hr) hr=WsReadChars(r,b,63,&n,0);
    if(!hr) hr=WsGetReaderNode(r,&no,0); { int c=!hr&&!strcmp(u(b),quer[i])&&no&&no->nodeType==WS_XML_NODE_TYPE_END_ELEMENT; bom+=c; printf("text %d: %s\n",i,c?"right":"WRONG"); } }
  printf("text=%s\n",bom==3?"ok":"failed"); return bom!=3;
}
int main(void){ setvbuf(stdout,0,_IONBF,0); if(WsCreateHeap(1<<24,0,0,0,&h,0)||WsCreateReader(0,0,&r,0)){ puts("no reader"); return 9; }
  return vazio()|texto(); }
