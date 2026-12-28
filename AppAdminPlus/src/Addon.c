/* AppAdmin+ Addon: extra features for the version list of App Admin (by UnlimApps).
 * Adds a cached version list, search, confirmation, copy ID, installed marker,
 * download history, and the default refresh control style.
 * This file contains no App Admin code; it hooks its classes at runtime. */
typedef void *id_t; typedef void *SEL; typedef void *Method; typedef void (*IMP)(void);
extern id_t objc_getClass(const char*); extern SEL sel_registerName(const char*);
extern void objc_msgSend(void); extern Method class_getInstanceMethod(id_t,SEL);
extern IMP method_setImplementation(Method,IMP); extern void syslog(int,const char*,...);
extern unsigned long long dispatch_time(unsigned long long,long long);
extern void dispatch_after_f(unsigned long long,void*,void*,void(*)(void*));
extern struct dq _dispatch_main_q; extern void*malloc(unsigned long); extern void free(void*);
#define S(n) sel_registerName(n)
#define C(n) objc_getClass(n)
#define M0(o,s) (((id_t(*)(id_t,SEL))objc_msgSend)((o),S(s)))
#define M1(o,s,a) (((id_t(*)(id_t,SEL,id_t))objc_msgSend)((o),S(s),(a)))
#define COUNT(o) (((unsigned long(*)(id_t,SEL))objc_msgSend)((o),S("count")))
typedef struct{double x,y;}P; typedef struct{double x,y,w,h;}R;
extern int class_addMethod(id_t,SEL,IMP,const char*); extern id_t objc_allocateClassPair(id_t,const char*,unsigned long);
extern void objc_registerClassPair(id_t); extern void objc_setAssociatedObject(id_t,const void*,id_t,unsigned long);
extern id_t objc_getAssociatedObject(id_t,const void*);
extern void *dispatch_get_global_queue(long,unsigned long); extern void dispatch_async_f(void*,void*,void(*)(void*));
#define M2(o,s,a,b) (((id_t(*)(id_t,SEL,id_t,id_t))objc_msgSend)((o),S(s),(a),(b)))
#define MI(o,s,a) (((id_t(*)(id_t,SEL,long))objc_msgSend)((o),S(s),(long)(a)))
#define INT(o,s) (((long(*)(id_t,SEL))objc_msgSend)((o),S(s)))
#define BOOLM(o,s,a) (((signed char(*)(id_t,SEL,id_t))objc_msgSend)((o),S(s),(a))&1)
static char kAll,kQuery,kInst,kPending;
static void (*origLoad)(id_t,SEL); static id_t (*origCell)(id_t,SEL,id_t,id_t); static void (*origSelect)(id_t,SEL,id_t,id_t);
static void (*origDismiss)(id_t,SEL,id_t); static id_t (*origFields)(id_t,SEL);
static void (*origGet)(id_t,SEL); static void (*origSet)(id_t,SEL,id_t);
static id_t str(const char*s){return ((id_t(*)(id_t,SEL,const char*))objc_msgSend)(C("NSString"),S("stringWithUTF8String:"),s);}
static id_t keyFor(id_t vc){return M1(str("UAVersionCache_"),"stringByAppendingString:",M0(M0(vc,"identifier"),"description"));}
static id_t defaults(void){return M0(C("NSUserDefaults"),"standardUserDefaults");}


static id_t desc(id_t o){return o?M0(o,"description"):str("");}
static id_t join(id_t a,id_t b){return M1(a,"stringByAppendingString:",b);}
static void alert(id_t title,id_t msg,id_t delegate,const char*cancel,const char*other){
    id_t a=((id_t(*)(id_t,SEL,id_t,id_t,id_t,id_t,id_t))objc_msgSend)(M0(C("UIAlertView"),"alloc"),
        S("initWithTitle:message:delegate:cancelButtonTitle:otherButtonTitles:"),title,msg,delegate,str(cancel),0);
    if(other) M1(a,"addButtonWithTitle:",str(other));
    M0(a,"show"); M0(a,"release");
}
/* search filter */
static void applyFilter(id_t self){
    id_t all=objc_getAssociatedObject(self,&kAll), q=objc_getAssociatedObject(self,&kQuery);
    if(!all) return;
    id_t out=M0(C("NSMutableArray"),"array");
    for(unsigned long i=0,n=COUNT(all);i<n;i++){
        id_t v=MI(all,"objectAtIndex:",i);
        if(!q||!INT(q,"length")||BOOLM(desc(M0(v,"bundle_version")),"containsString:",q)||BOOLM(desc(M0(v,"external_identifier")),"containsString:",q))
            M1(out,"addObject:",v);
    }
    origSet(self,S("setVersions:"),out);
    M0(M0(self,"tableView"),"reloadData");
}
static void searchChanged(id_t self,SEL c,id_t bar,id_t text){
    objc_setAssociatedObject(self,&kQuery,text,1); applyFilter(self);
}
static void searchDone(id_t self,SEL c,id_t bar){M0(bar,"resignFirstResponder");}
static void newSet(id_t self,SEL _cmd,id_t list){
    if(!COUNT(list)){ if(COUNT(objc_getAssociatedObject(self,&kAll))) return; origSet(self,_cmd,list); return; }
    objc_setAssociatedObject(self,&kAll,list,1); applyFilter(self);
    id_t out=M0(C("NSMutableArray"),"array");
    for(unsigned long i=0,n=COUNT(list);i<n;i++){ id_t d=M0(MI(list,"objectAtIndex:",i),"toDictionary"); if(d) M1(out,"addObject:",d); }
    if(!BOOLM(C("NSJSONSerialization"),"isValidJSONObject:",out)) return;
    id_t data=((id_t(*)(id_t,SEL,id_t,unsigned long,id_t*))objc_msgSend)(C("NSJSONSerialization"),S("dataWithJSONObject:options:error:"),out,0,0);
    if(data) M2(defaults(),"setObject:forKey:",data,keyFor(self));
}
static void newGet(id_t self,SEL _cmd){
    if(!COUNT(objc_getAssociatedObject(self,&kAll))){
        id_t data=M1(defaults(),"dataForKey:",keyFor(self));
        if(data){
            id_t arr=((id_t(*)(id_t,SEL,id_t,unsigned long,id_t*))objc_msgSend)(C("NSJSONSerialization"),S("JSONObjectWithData:options:error:"),data,0,0);
            id_t models=arr?M1(C("UAVersion"),"arrayOfModelsFromDictionaries:",arr):0;
            if(COUNT(models)){ objc_setAssociatedObject(self,&kAll,models,1); applyFilter(self); }
        }
    }
    origGet(self,_cmd);
}
/* installed app lookup */
static id_t installedProxy(id_t appID){
    long long want=((long long(*)(id_t,SEL))objc_msgSend)(desc(appID),S("longLongValue"));
    id_t apps=M0(M0(C("LSApplicationWorkspace"),"defaultWorkspace"),"allInstalledApplications");
    for(unsigned long i=0,n=COUNT(apps);i<n;i++){
        id_t p=MI(apps,"objectAtIndex:",i), item=M0(p,"itemID");
        if(item&&((long long(*)(id_t,SEL))objc_msgSend)(item,S("longLongValue"))==want) return p;
    }
    return 0;
}
static int same(id_t a,id_t b){return a&&b&&BOOLM(desc(a),"isEqualToString:",desc(b));}
static int isInstalled(id_t self,id_t v){
    id_t p=objc_getAssociatedObject(self,&kInst); if(!p) return 0;
    if(BOOLM(p,"respondsToSelector:",(id_t)S("externalVersionIdentifier"))){
        id_t ext=M0(p,"externalVersionIdentifier");
        if(ext&&INT(ext,"integerValue")) return same(ext,M0(v,"external_identifier"));
    }
    return same(M0(p,"shortVersionString"),M0(v,"bundle_version"));
}
static id_t rowVersion(id_t self,id_t path){return MI(M0(self,"versions"),"objectAtIndex:",INT(path,"row"));}
static id_t newCell(id_t self,SEL c,id_t table,id_t path){
    id_t cell=origCell(self,c,table,path), v=rowVersion(self,path);
    int inst=isInstalled(self,v);
    MI(cell,"setAccessoryType:",inst?3:0);
    id_t sub=desc(M0(v,"external_identifier"));
    M1(M0(cell,"detailTextLabel"),"setText:",inst?join(sub,str(" \xc2\xb7 Installed")):sub);
    return cell;
}
/* confirm before selecting */
static void newSelect(id_t self,SEL c,id_t table,id_t path){
    ((void(*)(id_t,SEL,id_t,signed char))objc_msgSend)(table,S("deselectRowAtIndexPath:animated:"),path,1);
    ((void(*)(id_t,SEL,signed char))objc_msgSend)(M0(self,"view"),S("endEditing:"),1);
    id_t v=rowVersion(self,path);
    objc_setAssociatedObject(self,&kPending,M0(v,"external_identifier"),1);
    alert(str("Download this version?"),join(join(str("Version "),desc(M0(v,"bundle_version"))),join(str("\nID "),desc(M0(v,"external_identifier")))),self,"Cancel","Download");
}
static void alertClicked(id_t self,SEL c,id_t a,long index){
    id_t p=objc_getAssociatedObject(self,&kPending);
    if(index==1&&p) M1(self,"dismissWithVersionIdentifier:",p);
    objc_setAssociatedObject(self,&kPending,0,1);
}
/* copy ID */
static void longPress(id_t self,SEL c,id_t g){
    if(INT(g,"state")!=1) return;
    id_t table=M0(self,"tableView");
    P pt=((P(*)(id_t,SEL,id_t))objc_msgSend)(g,S("locationInView:"),table);
    id_t path=((id_t(*)(id_t,SEL,P))objc_msgSend)(table,S("indexPathForRowAtPoint:"),pt);
    if(!path) return;
    id_t vid=desc(M0(rowVersion(self,path),"external_identifier"));
    M1(M0(C("UIPasteboard"),"generalPasteboard"),"setString:",vid);
    alert(str("Version ID Copied"),vid,0,"OK",0);
}
/* history */
static id_t history(void){
    id_t h=M1(defaults(),"arrayForKey:",str("UADownloadHistory"));
    return h?M0(M0(h,"mutableCopy"),"autorelease"):M0(C("NSMutableArray"),"array");
}
static void saveHistory(id_t h){M2(defaults(),"setObject:forKey:",h,str("UADownloadHistory"));}
typedef struct{id_t appID,name;} N;
static void setName(void*x){
    N*n=x; id_t h=history();
    for(unsigned long i=0,c=COUNT(h);i<c;i++){
        id_t e=MI(h,"objectAtIndex:",i);
        if(same(M1(e,"objectForKey:",str("app")),n->appID)){
            id_t m=M0(M0(e,"mutableCopy"),"autorelease"); M2(m,"setObject:forKey:",n->name,str("name"));
            ((void(*)(id_t,SEL,unsigned long,id_t))objc_msgSend)(h,S("replaceObjectAtIndex:withObject:"),i,m);
        }
    }
    saveHistory(h); M0(n->appID,"release"); M0(n->name,"release"); free(n);
}
static void fetchName(void*x){
    id_t appID=x, pool=M0(M0(C("NSAutoreleasePool"),"alloc"),"init");
    id_t url=M1(C("NSURL"),"URLWithString:",join(str("https://itunes.apple.com/lookup?id="),appID));
    id_t data=M1(C("NSData"),"dataWithContentsOfURL:",url);
    id_t json=data?((id_t(*)(id_t,SEL,id_t,unsigned long,id_t*))objc_msgSend)(C("NSJSONSerialization"),S("JSONObjectWithData:options:error:"),data,0,0):0;
    id_t res=json?M1(json,"objectForKey:",str("results")):0;
    id_t name=COUNT(res)?M1(MI(res,"objectAtIndex:",0),"objectForKey:",str("trackName")):0;
    if(name){ N*n=malloc(sizeof(N)); n->appID=appID; n->name=M0(name,"retain"); dispatch_async_f(&_dispatch_main_q,n,setName); }
    else M0(appID,"release");
    M0(pool,"drain");
}
static void record(id_t self,id_t vid){
    id_t appID=desc(M0(self,"identifier")), ver=str("Custom ID"), all=objc_getAssociatedObject(self,&kAll);
    for(unsigned long i=0,n=COUNT(all);i<n;i++){ id_t v=MI(all,"objectAtIndex:",i); if(same(M0(v,"external_identifier"),vid)){ver=desc(M0(v,"bundle_version"));break;} }
    id_t p=objc_getAssociatedObject(self,&kInst), name=p?M0(p,"localizedName"):0;
    id_t f=M0(M0(C("NSDateFormatter"),"alloc"),"init"); M1(f,"setDateFormat:",str("yyyy-MM-dd HH:mm"));
    id_t e=M0(C("NSMutableDictionary"),"dictionary");
    M2(e,"setObject:forKey:",appID,str("app"));
    M2(e,"setObject:forKey:",name?name:join(str("App "),appID),str("name"));
    M2(e,"setObject:forKey:",ver,str("version"));
    M2(e,"setObject:forKey:",desc(vid),str("vid"));
    M2(e,"setObject:forKey:",M1(f,"stringFromDate:",M0(C("NSDate"),"date")),str("date"));
    M0(f,"release");
    id_t h=history();
    ((void(*)(id_t,SEL,id_t,unsigned long))objc_msgSend)(h,S("insertObject:atIndex:"),e,0);
    while(COUNT(h)>50) M0(h,"removeLastObject");
    saveHistory(h);
    if(!name) dispatch_async_f(dispatch_get_global_queue(0,0),M0(appID,"retain"),fetchName);
}
static void newDismiss(id_t self,SEL c,id_t vid){ if(vid) record(self,vid); origDismiss(self,c,vid); }
static long histRows(id_t self,SEL c,id_t table,long section){return COUNT(history());}
static id_t histCell(id_t self,SEL c,id_t table,id_t path){
    id_t cell=M1(table,"dequeueReusableCellWithIdentifier:",str("h"));
    if(!cell) cell=M0(((id_t(*)(id_t,SEL,long,id_t))objc_msgSend)(M0(C("UITableViewCell"),"alloc"),S("initWithStyle:reuseIdentifier:"),3,str("h")),"autorelease");
    id_t e=MI(history(),"objectAtIndex:",INT(path,"row"));
    M1(M0(cell,"textLabel"),"setText:",join(join(M1(e,"objectForKey:",str("name")),str("  ")),M1(e,"objectForKey:",str("version"))));
    M1(M0(cell,"detailTextLabel"),"setText:",join(join(M1(e,"objectForKey:",str("date")),str(" \xc2\xb7 ID ")),M1(e,"objectForKey:",str("vid"))));
    return cell;
}
static void histSelect(id_t self,SEL c,id_t table,id_t path){
    ((void(*)(id_t,SEL,id_t,signed char))objc_msgSend)(table,S("deselectRowAtIndexPath:animated:"),path,1);
    id_t vid=M1(MI(history(),"objectAtIndex:",INT(path,"row")),"objectForKey:",str("vid"));
    M1(M0(C("UIPasteboard"),"generalPasteboard"),"setString:",vid);
    alert(str("Version ID Copied"),vid,0,"OK",0);
}
static void histClear(id_t self,SEL c){saveHistory(M0(C("NSArray"),"array"));M0(M0(self,"tableView"),"reloadData");}
static id_t barButton(const char*title,id_t target,const char*action){
    return M0(((id_t(*)(id_t,SEL,id_t,long,id_t,SEL))objc_msgSend)(M0(C("UIBarButtonItem"),"alloc"),S("initWithTitle:style:target:action:"),str(title),0,target,S(action)),"autorelease");
}
static void showHistory(id_t self,SEL c){
    id_t vc=M0(MI(M0(C("UAHistoryController"),"alloc"),"initWithStyle:",0),"autorelease");
    M1(vc,"setTitle:",str("Download History"));
    M1(M0(vc,"navigationItem"),"setRightBarButtonItem:",barButton("Clear",vc,"uaClear"));
    ((void(*)(id_t,SEL,id_t,signed char))objc_msgSend)(M0(self,"navigationController"),S("pushViewController:animated:"),vc,1);
}
static id_t newFields(id_t self,SEL c){
    id_t a=M0(M0(origFields(self,c),"mutableCopy"),"autorelease");
    id_t d=M0(C("NSMutableDictionary"),"dictionary");
    M2(d,"setObject:forKey:",str("Download History"),str("title"));
    M2(d,"setObject:forKey:",str("History"),str("header"));
    M2(d,"setObject:forKey:",str("uaShowHistory"),str("action"));
    M1(a,"addObject:",d); return a;
}
/* version list setup */
static void newLoad(id_t self,SEL c){
    origLoad(self,c);
    id_t rc=M0(self,"refreshControl"); M1(rc,"setBackgroundColor:",0); M1(rc,"setTintColor:",0);
    objc_setAssociatedObject(self,&kInst,installedProxy(M0(self,"identifier")),1);
    id_t table=M0(self,"tableView");
    R r={0,0,320,44};
    id_t bar=((id_t(*)(id_t,SEL,R))objc_msgSend)(M0(C("UISearchBar"),"alloc"),S("initWithFrame:"),r);
    M1(bar,"setPlaceholder:",str("Search version or ID")); M1(bar,"setDelegate:",self);
    M1(table,"setTableHeaderView:",bar); M0(bar,"release"); MI(table,"setKeyboardDismissMode:",1);
    id_t g=((id_t(*)(id_t,SEL,id_t,SEL))objc_msgSend)(M0(C("UILongPressGestureRecognizer"),"alloc"),S("initWithTarget:action:"),self,S("uaLongPress:"));
    M1(table,"addGestureRecognizer:",g); M0(g,"release");
}
static int swap(id_t c,const char*sel,IMP f,void*orig){
    Method m=class_getInstanceMethod(c,S(sel)); if(!m){syslog(4,"AppAdminPlus missing %s",sel);return 0;}
    *(IMP*)orig=method_setImplementation(m,f); return 1;
}
static void setup(void*x){
    id_t c=C("UAPossibleVersionsController"); if(!c) return;
    class_addMethod(c,S("searchBar:textDidChange:"),(IMP)searchChanged,"v@:@@");
    class_addMethod(c,S("searchBarSearchButtonClicked:"),(IMP)searchDone,"v@:@");
    class_addMethod(c,S("alertView:clickedButtonAtIndex:"),(IMP)alertClicked,"v@:@q");
    class_addMethod(c,S("uaLongPress:"),(IMP)longPress,"v@:@");
    swap(c,"setVersions:",(IMP)newSet,&origSet);
    swap(c,"getLatestVersions",(IMP)newGet,&origGet);
    swap(c,"viewDidLoad",(IMP)newLoad,&origLoad);
    swap(c,"tableView:cellForRowAtIndexPath:",(IMP)newCell,&origCell);
    swap(c,"tableView:didSelectRowAtIndexPath:",(IMP)newSelect,&origSelect);
    swap(c,"dismissWithVersionIdentifier:",(IMP)newDismiss,&origDismiss);
    id_t hc=objc_allocateClassPair(C("UITableViewController"),"UAHistoryController",0);
    if(hc){
        class_addMethod(hc,S("tableView:numberOfRowsInSection:"),(IMP)histRows,"q@:@q");
        class_addMethod(hc,S("tableView:cellForRowAtIndexPath:"),(IMP)histCell,"@@:@@");
        class_addMethod(hc,S("tableView:didSelectRowAtIndexPath:"),(IMP)histSelect,"v@:@@");
        class_addMethod(hc,S("uaClear"),(IMP)histClear,"v@:");
        objc_registerClassPair(hc);
        id_t sv=C("UAPPSettingsViewController");
        if(sv){ class_addMethod(sv,S("uaShowHistory"),(IMP)showHistory,"v@:"); swap(C("UAPPSettings"),"fields",(IMP)newFields,&origFields); }
    }
    syslog(4,"AppAdminPlus hooked");
}
__attribute__((constructor)) static void init(void){
    dispatch_after_f(dispatch_time(0,500000000),&_dispatch_main_q,0,setup);
}
