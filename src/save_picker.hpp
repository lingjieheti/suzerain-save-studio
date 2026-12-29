#pragma once
#include <atomic>
#include <thread>
#include <shobjidl.h>
#include "save_discovery.hpp"

void paintArchiveIcon(HDC dc,int x,int y,int pixels);

// The picker owns its controls and fonts. Discovery never touches the editor or files.
namespace save_picker {
enum { LIST=410, FILTER, ADD_FOLDER, RESCAN, STATUS, PATH, CAMPAIGN_FILTER, BROWSE, DEMO_MAIN, DEMO_RIZIA, LIVE_MODE, APPEARANCE, CLEAR_SEARCH, SUPPORT, DEMO_NEUTRAL, START_SCAN=WM_APP+44 };
inline std::vector<fs::path> extraRoots;
struct State {
    HWND win{}, list{}, filter{}, clearSearch{}, campaign{}, status{}, path{}, add{}, refresh{}, open{}, cancelButton{}, heading{};
    HWND browse{}, live{}, appearance{}, support{}, practiceTitle{}, practiceHint{}, mainDemo{}, riziaDemo{}, lensDemo{}, empty{};
    UINT dpi=96;
    HFONT font{}, small{}, bold{}, subheading{}, emphasis{}, number{};
    HIMAGELIST rowHeight{};
    std::vector<fs::path> roots;
    rizia::discovery::Result result;
    std::vector<size_t> rows, order;
    int sortColumn=4;
    bool descending=true;
    fs::path choice;
    fs::path preferredPath;
    int chosenDemo=0, appearanceIndex=-1, finishIndex=-1;
    typography::ChineseFont fontPreference=typography::Automatic;
    bool stacked=false, positioning=false, pointerReflection=false;
    RECT library{}, practice{}, searchFrame{}, headingIcon{};
    HDC backdrop{};
    HBITMAP backdropBitmap{};
    HGDIOBJ previousBitmap{};
    void clearBackdrop(){
        if(backdrop){
            SelectObject(backdrop,previousBitmap);
            DeleteObject(backdropBitmap);
            DeleteDC(backdrop);
            backdrop=nullptr;
        }
    }
    int footerY=0;
    std::thread worker;
    std::atomic_bool cancel{false}, done{false};
    bool busy=false, populating=false;
    std::wstring error;
    ~State(){ stop(); clearBackdrop(); if(rowHeight)ImageList_Destroy(rowHeight); for(auto f:{font,small,bold,subheading,emphasis,number})if(f)DeleteObject(f); }
    void stop(){cancel.store(true);if(worker.joinable())worker.join();busy=false;}
    int scale(int n)const{return MulDiv(n,dpi,96);}
    void move(HWND h,int x,int y,int w,int he){MoveWindow(h,scale(x),scale(y),scale(std::max(1,w)),scale(std::max(1,he)),TRUE);}
    RECT box(int x,int y,int w,int h)const{return {scale(x),scale(y),scale(x+w),scale(y+h)};}
};
inline State* state(HWND w){return reinterpret_cast<State*>(GetWindowLongPtrW(w,DWLP_USER));}

inline HWND child(State& s,const wchar_t* cls,const wchar_t* text,DWORD style,int id,DWORD ex=0){
    auto h=CreateWindowExW(ex,cls,tr(text).c_str(),WS_CHILD|WS_VISIBLE|style,0,0,0,0,s.win,(HMENU)(INT_PTR)id,GetModuleHandleW(nullptr),nullptr);
    if(!h)throw WinFailure(L"无法创建存档列表："+winError());
    SendMessageW(h,WM_SETFONT,(WPARAM)s.font,TRUE);return h;
}
inline void setFonts(State& s){
    const auto faces=typography::chooseFaces(i18n::language);
    auto make=[&](int dip,const wchar_t* face,LONG weight=FW_NORMAL){return typography::make(s.dpi,dip,face,weight);};
    HFONT old[]={s.font,s.small,s.bold,s.subheading,s.emphasis,s.number};
    s.font=make(14,faces.text);s.small=make(13,faces.text);
    s.bold=make(29,faces.emphasis,faces.emphasisWeight);s.subheading=make(18,faces.emphasis,faces.emphasisWeight);
    s.emphasis=make(14,faces.emphasis,faces.emphasisWeight);
    s.number=make(14,typography::numbers);
    EnumChildWindows(s.win,[](HWND h,LPARAM p){auto&s=*reinterpret_cast<State*>(p);SendMessageW(h,WM_SETFONT,(WPARAM)s.font,TRUE);return TRUE;},(LPARAM)&s);
    for(auto h:{s.status,s.path,s.practiceHint})if(h)SendMessageW(h,WM_SETFONT,(WPARAM)s.small,TRUE);
    if(s.heading)SendMessageW(s.heading,WM_SETFONT,(WPARAM)s.bold,TRUE);
    if(s.practiceTitle)SendMessageW(s.practiceTitle,WM_SETFONT,(WPARAM)s.subheading,TRUE);
    if(s.campaign){
        SendMessageW(s.campaign,CB_SETITEMHEIGHT,static_cast<WPARAM>(-1),s.scale(23));
        SendMessageW(s.campaign,CB_SETITEMHEIGHT,0,s.scale(26));
    }
    for(auto f:old)if(f)DeleteObject(f);
    if(s.list){auto oldImage=s.rowHeight;s.rowHeight=ImageList_Create(1,s.scale(49),ILC_COLOR32,1,1);ListView_SetImageList(s.list,s.rowHeight,LVSIL_SMALL);if(oldImage)ImageList_Destroy(oldImage);}
}
inline void layoutSearch(State& s){
    const bool showClear=GetWindowTextLengthW(s.filter)>0;
    RECT input=s.searchFrame;
    input.left+=s.scale(33);input.top+=s.scale(4);input.right-=s.scale(showClear?38:12);
    MoveWindow(s.filter,input.left,input.top,std::max<LONG>(1,input.right-input.left),s.scale(22),TRUE);
    MoveWindow(s.clearSearch,s.searchFrame.right-s.scale(35),s.searchFrame.top+s.scale(3),s.scale(24),s.scale(24),TRUE);
    visible(s.clearSearch,showClear);
}
inline void layout(State& s){
    if(!s.empty)return;
    s.clearBackdrop();
    s.positioning=true;
    RECT r{};GetClientRect(s.win,&r);
    const int w=MulDiv(r.right,96,s.dpi), h=MulDiv(r.bottom,96,s.dpi);
    const bool compact=h<500;
    s.stacked=w<830;
    const int margin=s.stacked?16:24;
    const int inner=w-2*margin, top=compact?7:17, headerH=compact?43:59;
    const int bodyY=top+headerH+6;
    const int gap=s.stacked?8:18, rail=std::clamp(inner*28/100,216,292);
    const int cardW=s.stacked?inner:inner-rail-gap;
    const int pad=s.stacked?10:14;
    s.footerY=h-(compact?48:62);
    const int bodyBottom=s.footerY-(compact?7:12);
    const int cardBottom=s.stacked?bodyBottom-(compact?97:104)-gap:bodyBottom;
    const int tableInset=s.stacked?5:9;
    const int tableX=margin+tableInset, tableTop=bodyY+(compact?45:55);
    const int tableWidth=cardW-2*tableInset, tableBottom=cardBottom-(compact?38:46);
    const int campaignW=std::clamp(cardW/3,120,165);
    const int filterX=margin+pad, filterY=bodyY+(compact?7:12);
    const int filterW=cardW-pad*2-campaignW-8;
    s.library=s.box(margin,bodyY,cardW,cardBottom-bodyY);
    s.searchFrame=s.box(filterX,filterY,filterW,30);
    const bool narrowHeader=w<660;
    const int headingX=margin+(narrowHeader?0:52);
    const int browseWidth=narrowHeader?103:143;
    const int appearanceWidth=narrowHeader?138:179;
    const int browseX=w-margin-browseWidth;
    const int appearanceX=browseX-18-appearanceWidth;
    const int actionY=top+(compact?3:8);
    s.headingIcon=narrowHeader?RECT{}:s.box(margin,top+(compact?2:6),42,42);
    SendMessageW(s.heading,WM_SETFONT,(WPARAM)(narrowHeader?s.subheading:s.bold),FALSE);
    s.move(s.heading,headingX,actionY-4,appearanceX-headingX-9,43);
    s.move(s.appearance,appearanceX,actionY,appearanceWidth,35);
    s.move(s.browse,browseX,actionY,browseWidth,35);
    layoutSearch(s);
    s.move(s.campaign,filterX+filterW+8,filterY+1,campaignW,210);
    s.move(s.list,tableX,tableTop,tableWidth,std::max(28,tableBottom-tableTop));
    s.move(s.empty,tableX,tableTop,tableWidth,std::max(28,tableBottom-tableTop));
    const int toolsY=tableBottom+(compact?2:6);
    const int addW=s.stacked?121:141, refreshW=s.stacked?95:108;
    s.move(s.add,margin+pad,toolsY,addW,31);
    s.move(s.refresh,margin+pad+addW+6,toolsY,refreshW,31);
    int statusX=margin+pad+addW+refreshW+20;
    s.move(s.status,statusX,toolsY+6,margin+cardW-pad-statusX,22);
    auto hint=tr(L"可体验编辑功能，无法在游戏中载入。");
    if(!s.stacked&&i18n::language<=1){
        auto split=hint.find(L'，');
        if(split!=std::wstring::npos)hint.insert(split+1,L"\r\n");
    }
    if(textOf(s.practiceHint)!=hint)rawText(s.practiceHint,hint);
    if(s.stacked){
        const int y=cardBottom+gap;
        const int liveWidth=std::clamp(inner/4,118,160);
        const int practiceW=inner-liveWidth-gap;
        s.practice=s.box(margin,y,practiceW,bodyBottom-y);
        s.move(s.practiceTitle,margin+pad,y+3,practiceW-pad*2,26);
        s.move(s.practiceHint,margin+pad,y+29,practiceW-pad*2,32);
        const int itemWidth=(practiceW-pad*2-12)/3;
        const int by=y+62, bh=compact?29:34;
        s.move(s.mainDemo,margin+pad,by,itemWidth,bh);
        s.move(s.riziaDemo,margin+pad+itemWidth+6,by,itemWidth,bh);
        s.move(s.lensDemo,margin+pad+2*(itemWidth+6),by,itemWidth,bh);
        s.move(s.live,margin+practiceW+gap,y,liveWidth,bodyBottom-y);
    }else{
        // Keep the library and its practice saves together. The separate
        // in-game action remains reachable without competing with Open.
        const int x=margin+cardW+gap;
        const int liveHeight=compact?48:68;
        const int step=compact?38:std::clamp((bodyBottom-bodyY-190)/3,42,54);
        const int buttonY=bodyY+(compact?76:98);
        const int practiceBottom=buttonY+3*step+9;
        s.practice=s.box(x,bodyY,rail,practiceBottom-bodyY);
        s.move(s.practiceTitle,x+16,bodyY+(compact?8:15),rail-32,29);
        const int hintY=bodyY+(compact?39:47);
        s.move(s.practiceHint,x+16,hintY,rail-32,buttonY-hintY);
        s.move(s.mainDemo,x+6,buttonY,rail-12,step);
        s.move(s.riziaDemo,x+6,buttonY+step,rail-12,step);
        s.move(s.lensDemo,x+6,buttonY+2*step,rail-12,step);
        s.move(s.live,x,practiceBottom+(compact?8:15),rail,liveHeight);
    }
    const int footerButtons=s.footerY+(compact?6:12);
    HDC dc=GetDC(s.win);
    auto previousFont=SelectObject(dc,s.emphasis);
    const auto openCaption=textOf(s.open);SIZE extent{};
    GetTextExtentPoint32W(dc,openCaption.c_str(),static_cast<int>(openCaption.size()),&extent);
    const int supportWidth=MulDiv(typography::width(dc,s.font,textOf(s.support)),96,s.dpi)+18;
    SelectObject(dc,previousFont);ReleaseDC(s.win,dc);
    const int openWidth=std::clamp(MulDiv(extent.cx,96,s.dpi)+44,141,210);
    const int openX=w-margin-openWidth, cancelX=openX-108;
    const int supportX=cancelX-supportWidth-6;
    s.move(s.path,margin,footerButtons+6,supportX-margin-8,23);
    s.move(s.support,supportX,footerButtons,supportWidth,34);
    s.move(s.cancelButton,cancelX,footerButtons,100,34);
    s.move(s.open,openX,footerButtons,openWidth,34);
    const int columns=tableWidth-20;
    // Slot type and campaign name share the second line and a native subitem.
    // Date and time occupy separate lines so both stay visible at compact widths.
    int widths[]={0,columns>=570?134:columns>=510?90:84,0,columns>=510?59:52,columns>=510?109:98};
    widths[0]=std::max(108,columns-widths[1]-widths[2]-widths[3]-widths[4]);
    for(int i=0;i<5;++i)ListView_SetColumnWidth(s.list,i,s.scale(widths[i]));
    s.positioning=false;
    RedrawWindow(s.win,nullptr,nullptr,RDW_INVALIDATE|RDW_ALLCHILDREN);
}
inline int selected(const State& s){return ListView_GetNextItem(s.list,-1,LVNI_SELECTED);}
inline void selection(State& s,bool remember=false){
    int i=selected(s);bool valid=!s.busy&&i>=0&&i<(int)s.rows.size();
    EnableWindow(s.open,valid);
    if(valid && remember)s.preferredPath=s.result.saves[s.rows[i]].path;
    rawText(s.path,valid?s.result.saves[s.rows[i]].path.wstring():L"");
}
#include "save_query.hpp"
// Discovery returns newest first. Cache an independent ordering for each
// header click, so typing in the filter never repeats a sort or touches disk.
inline void orderSaves(State& s){
    const auto& saves=s.result.saves;
    s.order.clear();
    for(size_t i=0;i<saves.size();++i)s.order.push_back(i);
    if(s.sortColumn==4 && s.descending)return;
    std::vector<std::wstring> labels;
    if(s.sortColumn==0 || s.sortColumn==1){
        labels.reserve(saves.size());
        for(const auto& save:saves)labels.push_back(s.sortColumn==0?save.path.filename().wstring():campaignLabel(save.story));
    }
    std::stable_sort(s.order.begin(),s.order.end(),[&](size_t a,size_t b){
        if(s.descending)std::swap(a,b);
        if(s.sortColumn==4)return saves[a].mtime<saves[b].mtime;
        if(s.sortColumn==3){
            const auto x=lensInteger(saves[a].turn),y=lensInteger(saves[b].turn);
            if(bool(x)!=bool(y))return s.descending?!x:bool(x); // Unknown turns go last in both directions.
            return x<y;
        }
        return CompareStringOrdinal(labels[a].c_str(),-1,labels[b].c_str(),-1,TRUE)==CSTR_LESS_THAN;
    });
}
inline void fill(State& s){
    // Seed the first available result once; only an explicit selection replaces it.
    const auto& keep=s.preferredPath;
    s.populating=true;SendMessageW(s.list,WM_SETREDRAW,FALSE,0);ListView_DeleteAllItems(s.list);s.rows.clear();
    const auto query=parseSaveQuery(textOf(s.filter));
    int at=-1;auto campaign=(int)SendMessageW(s.campaign,CB_GETCURSEL,0,0);
    if(s.order.size()!=s.result.saves.size())orderSaves(s);
    for(size_t n:s.order){const auto& save=s.result.saves[n];
        if((campaign==1&&save.story!="StoryPack_Main")||(campaign==2&&save.story!="StoryPack_Rizia")||
           (campaign==3&&save.story!=rizia::kNeutralLensStory))continue;
        auto name=save.path.filename().wstring();
        const auto* slot=saveSlot(name);
        if(!matchesSave(save,query,slot))continue;
        int row=(int)s.rows.size();s.rows.push_back(n);
        LVITEMW item{};item.mask=LVIF_TEXT;item.iItem=row;item.pszText=name.data();ListView_InsertItem(s.list,&item);
        std::wstring cells[]={campaignLabel(save.story),saveSubtitle(slot,wide(save.campaignName)),wide(save.turn),
                              save.modifiedText.empty()?tr(L"未知时间"):save.modifiedText};
        for(int c=0;c<4;++c)ListView_SetItemText(s.list,row,c+1,cells[c].data());
        if(save.path==keep)at=row;
        else if(at<0 && !keep.empty() && CompareStringOrdinal(save.path.c_str(),-1,keep.c_str(),-1,TRUE)==CSTR_EQUAL){
            // A case-sensitive directory can contain distinct files with these two spellings.
            std::error_code ec;
            if(fs::equivalent(save.path,keep,ec))at=row;
        }
    }
    if(at<0&&!s.rows.empty())at=0;
    if(at>=0){ListView_SetItemState(s.list,at,LVIS_SELECTED|LVIS_FOCUSED,LVIS_SELECTED|LVIS_FOCUSED);ListView_EnsureVisible(s.list,at,FALSE);}
    SendMessageW(s.list,WM_SETREDRAW,TRUE,0);InvalidateRect(s.list,nullptr,TRUE);s.populating=false;
    selection(s,s.preferredPath.empty());
    std::wstring status;
    if(s.sortColumn!=4 || !s.descending || s.rows.size()!=s.result.saves.size() || s.rows.empty())status=std::to_wstring(s.rows.size())+L" / "+std::to_wstring(s.result.saves.size());
    else status=std::to_wstring(s.rows.size())+L" 个存档 · 最新在前";
    if(s.result.truncated)status+=L" · 已到搜索上限";
    else if(s.result.errors)status+=L" · 部分文件无法读取";
    setText(s.status,status);
    setText(s.empty,!s.error.empty()?s.error:s.result.saves.empty()?L"未找到存档，请添加文件夹。":L"没有匹配的存档");
    ShowWindow(s.list,s.rows.empty()?SW_HIDE:SW_SHOW);
    ShowWindow(s.empty,s.rows.empty()?SW_SHOW:SW_HIDE);
    layoutSearch(s);
}
inline void start(State& s){
    if(s.busy)return;
    // Keep keyboard input in the picker when its current action becomes unavailable.
    HWND focus=GetFocus();
    if(focus==s.refresh || focus==s.add || focus==s.open || focus==s.list)
        SetFocus(s.filter);
    s.stop();s.cancel.store(false);s.done.store(false);s.error.clear();s.result={};s.rows.clear();s.order.clear();
    s.populating=true;ListView_DeleteAllItems(s.list);s.populating=false;s.busy=true;
    layoutSearch(s);
    setText(s.status,L"");setText(s.path,L"");setText(s.empty,L"正在搜索…");
    ShowWindow(s.list,SW_HIDE);ShowWindow(s.empty,SW_SHOW);
    for(auto h:{s.open,s.refresh,s.add})EnableWindow(h,FALSE);
    // Captured roots cannot change until the worker finishes; all UI updates stay on the UI thread.
    auto roots=s.roots;
    s.worker=std::thread([&s,roots]{
        try{
            rizia::discovery::Limits limits;limits.cancel=&s.cancel;
            auto result=rizia::discovery::scan(roots,limits);
            // Cache the exact displayed timestamps once per scan, away from the UI thread.
            for(auto& save:result.saves){
                if(s.cancel.load())break;
                save.modifiedText=formatLocalStamp(save_backup::lastWriteStamp(save.path));
            }
            if(!s.cancel.load())s.result=std::move(result);
        }
        catch(const std::exception&){s.error=L"搜索失败，请刷新或添加文件夹";}
        catch(...){s.error=L"搜索失败，请刷新或添加文件夹";}
        s.done.store(true,std::memory_order_release);
    });
    if(!SetTimer(s.win,1,100,nullptr)){s.stop();throw WinFailure(L"无法启动存档搜索。");}
}
inline fs::path folder(HWND owner){
    IFileOpenDialog* dialog=nullptr;fs::path result;
    HRESULT hr=CoCreateInstance(CLSID_FileOpenDialog,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&dialog));
    if(FAILED(hr))throw WinFailure(L"无法打开文件夹选择窗口。");
    struct Release {IFileOpenDialog*p;~Release(){p->Release();}} cleanup{dialog};
    DWORD flags=0;dialog->GetOptions(&flags);dialog->SetOptions(flags|FOS_PICKFOLDERS|FOS_FORCEFILESYSTEM|FOS_PATHMUSTEXIST);
    auto title=tr(L"选择存档文件夹");dialog->SetTitle(title.c_str());hr=dialog->Show(owner);
    if(SUCCEEDED(hr)){IShellItem* item=nullptr;if(SUCCEEDED(dialog->GetResult(&item))){PWSTR p=nullptr;if(SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH,&p))){try{result=p;}catch(...){CoTaskMemFree(p);item->Release();throw;}CoTaskMemFree(p);}item->Release();}}
    else if(hr!=HRESULT_FROM_WIN32(ERROR_CANCELLED))throw WinFailure(L"无法选择这个文件夹。");
    return result;
}
inline void accept(State& s){
    if(s.busy)return;int i=selected(s);if(i<0||i>=(int)s.rows.size())return;
    s.choice=s.result.saves[s.rows[i]].path;EndDialog(s.win,IDOK);
}
#include "picker_design.hpp"
inline void applyPickerAppearance(State& s) {
    s.appearanceIndex=Theme::index();
    s.fontPreference=typography::selected;
    s.finishIndex=static_cast<int>(glass::effectiveFinish());
    s.pointerReflection=glass::followsPointer();
    Theme::caption(s.win);
    SetWindowTheme(s.list,Theme::dark()?L"DarkMode_Explorer":L"Explorer",nullptr);
    ListView_SetBkColor(s.list,Theme::panel);
    ListView_SetTextBkColor(s.list,Theme::panel);
    ListView_SetTextColor(s.list,Theme::text);
    rawText(s.appearance,std::wstring(Theme::label())+L" · "+Theme::name(Theme::index()));
    setFonts(s);
    layout(s);
    RedrawWindow(s.win,nullptr,nullptr,RDW_INVALIDATE|RDW_ERASE|RDW_FRAME|RDW_ALLCHILDREN);
}
inline INT_PTR CALLBACK proc(HWND w,UINT m,WPARAM wp,LPARAM lp){
    if(themeMenuMessage(m,wp,lp))return TRUE;
    State* p=state(w);
    try{
        if(m==WM_INITDIALOG){p=reinterpret_cast<State*>(lp);SetWindowLongPtrW(w,DWLP_USER,(LONG_PTR)p);auto&s=*p;s.win=w;SetWindowTextW(w,APP_TITLE);s.dpi=GetDpiForWindow(w);if(!s.dpi)s.dpi=96;setFonts(s);
            s.heading=child(s,L"STATIC",L"选择存档",SS_OWNERDRAW,0);
            s.filter=child(s,L"EDIT",L"",WS_TABSTOP|ES_AUTOHSCROLL,FILTER);
            s.clearSearch=child(s,L"BUTTON",L"清除搜索",WS_TABSTOP|BS_OWNERDRAW,CLEAR_SEARCH);
            SetWindowSubclass(s.clearSearch,buttonProc,1,0);
            s.campaign=child(s,L"COMBOBOX",L"",WS_TABSTOP|CBS_DROPDOWNLIST|CBS_OWNERDRAWFIXED|CBS_HASSTRINGS|WS_VSCROLL,CAMPAIGN_FILTER);
            SetWindowSubclass(s.campaign,campaignFaceProc,1,(DWORD_PTR)&s);
            for(const auto* name:{L"All campaigns",L"Sordland",L"Rizia",L"The Neutral Lens"}){auto text=tr(name);SendMessageW(s.campaign,CB_ADDSTRING,0,(LPARAM)text.c_str());}SendMessageW(s.campaign,CB_SETCURSEL,0,0);
            s.add=child(s,L"BUTTON",L"添加文件夹",WS_TABSTOP|BS_OWNERDRAW,ADD_FOLDER);s.refresh=child(s,L"BUTTON",L"刷新",WS_TABSTOP|BS_OWNERDRAW,RESCAN);
            s.list=child(s,WC_LISTVIEWW,L"存档列表",WS_TABSTOP|LVS_REPORT|LVS_SINGLESEL|LVS_SHOWSELALWAYS|LVS_SHAREIMAGELISTS,LIST);
            configureSearchField(s.filter,s.list,L"文件名、战役、回合或时间");
            ListView_SetExtendedListViewStyle(s.list,LVS_EX_FULLROWSELECT|LVS_EX_DOUBLEBUFFER|LVS_EX_LABELTIP);
            const wchar_t* cols[]={L"文件名",L"战役",L"存档详情",L"回合",L"修改时间"};for(int i=0;i<5;++i){LVCOLUMNW c{};c.mask=LVCF_TEXT|LVCF_WIDTH;auto title=tr(cols[i]);c.pszText=title.data();c.cx=s.scale(120);ListView_InsertColumn(s.list,i,&c);}
            SetWindowSubclass(ListView_GetHeader(s.list),header,1,(DWORD_PTR)&s);
            s.path=child(s,L"STATIC",L"",SS_OWNERDRAW,PATH);
            s.status=child(s,L"STATIC",L"正在搜索…",SS_RIGHT|SS_ENDELLIPSIS,STATUS);
            s.practiceTitle=child(s,L"STATIC",L"内置练习示例",SS_OWNERDRAW,0);
            s.practiceHint=child(s,L"STATIC",L"可体验编辑功能，无法在游戏中载入。",SS_OWNERDRAW,0);
            s.mainDemo=child(s,L"BUTTON",L"索德兰示例",WS_TABSTOP|BS_OWNERDRAW,DEMO_MAIN);
            s.riziaDemo=child(s,L"BUTTON",L"里奇亚示例",WS_TABSTOP|BS_OWNERDRAW,DEMO_RIZIA);
            s.lensDemo=child(s,L"BUTTON",L"The Neutral Lens",WS_TABSTOP|BS_OWNERDRAW,DEMO_NEUTRAL);
            s.browse=child(s,L"BUTTON",L"手动打开",WS_TABSTOP|BS_OWNERDRAW,BROWSE);
            s.appearance=child(s,L"BUTTON",L"",WS_TABSTOP|BS_OWNERDRAW,APPEARANCE);
            s.live=child(s,L"BUTTON",L"实时模式",WS_TABSTOP|BS_OWNERDRAW,LIVE_MODE);
            s.support=child(s,L"BUTTON",sponsor_text::get(sponsor_text::Key::Title),WS_TABSTOP|BS_OWNERDRAW,SUPPORT);
            s.open=child(s,L"BUTTON",L"打开所选",WS_TABSTOP|BS_OWNERDRAW,IDOK);s.cancelButton=child(s,L"BUTTON",L"取消",WS_TABSTOP|BS_OWNERDRAW,IDCANCEL);
            s.empty=child(s,L"STATIC",L"正在搜索…",SS_OWNERDRAW,0);
            for(auto button:{s.add,s.refresh,s.mainDemo,s.riziaDemo,s.lensDemo,s.appearance,s.browse,s.live,s.support,s.open,s.cancelButton})SetWindowSubclass(button,buttonProc,1,0);
            applyPickerAppearance(s);RECT owner{},area{};GetWindowRect(g.win,&owner);MONITORINFO mi{};mi.cbSize=sizeof(mi);GetMonitorInfoW(MonitorFromWindow(g.win,MONITOR_DEFAULTTONEAREST),&mi);area=mi.rcWork;
            int width=std::min(s.scale(1010),(int)(area.right-area.left)),height=std::min(s.scale(624),(int)(area.bottom-area.top));
            int x=std::max((int)area.left,std::min((int)area.right-width,(int)(owner.left+owner.right-width)/2));int y=std::max((int)area.top,std::min((int)area.bottom-height,(int)(owner.top+owner.bottom-height)/2));
            SetWindowPos(w,nullptr,x,y,width,height,SWP_NOZORDER);layout(s);EnableWindow(s.open,FALSE);
            SetFocus(s.filter);PostMessageW(w,START_SCAN,0,0);return FALSE;
        }
        if(!p)return FALSE;auto&s=*p;
        switch(m){
        case WM_ACTIVATE:
            if(LOWORD(wp)!=WA_INACTIVE&&s.appearanceIndex>=0){
                syncAppearance();
                if(s.appearanceIndex!=Theme::index() || s.fontPreference!=typography::selected ||
                   s.finishIndex!=static_cast<int>(glass::effectiveFinish()))applyPickerAppearance(s);
                else if(s.pointerReflection!=glass::followsPointer()) {
                    s.pointerReflection=glass::followsPointer();
                    RedrawWindow(w,nullptr,nullptr,RDW_INVALIDATE|RDW_ALLCHILDREN);
                }
            }
            break;
        case WM_SYSCOLORCHANGE:case WM_SETTINGCHANGE:
            glass::refreshSettings();
            applyPickerAppearance(s);
            return TRUE;
        case WM_LBUTTONDOWN:
            if(focusSearchWell(s.filter,s.searchFrame,lp))return TRUE;
            break;
        case START_SCAN:
            s.preferredPath=g.file.lexically_normal();
            start(s);return TRUE;
        case WM_TIMER:if(wp==1&&s.done.load(std::memory_order_acquire)){KillTimer(w,1);if(s.worker.joinable())s.worker.join();s.busy=false;for(auto h:{s.refresh,s.add})EnableWindow(h,TRUE);fill(s);}return TRUE;
        case WM_COMMAND:{int id=LOWORD(wp);if(id==IDCANCEL){s.stop();EndDialog(w,IDCANCEL);return TRUE;}if(id==IDOK){accept(s);return TRUE;}
            if(id==DEMO_MAIN||id==DEMO_RIZIA||id==DEMO_NEUTRAL){s.chosenDemo=id==DEMO_MAIN?demo::sordland:id==DEMO_RIZIA?demo::rizia:demo::neutralLens;s.stop();EndDialog(w,IDOK);return TRUE;}
            if(id==BROWSE){auto picked=pickFile(false,0,w);if(!picked.empty()){s.choice=picked;s.stop();EndDialog(w,IDOK);}return TRUE;}
            if(id==LIVE_MODE){live_setup::show(w);return TRUE;}
            if(id==SUPPORT && HIWORD(wp)==BN_CLICKED){sponsor::show(w);return TRUE;}
            if(id==APPEARANCE){
                applyAppearanceCommand(pickAppearance(w,s.appearance));
                if(s.appearanceIndex!=Theme::index() || s.fontPreference!=typography::selected ||
                   s.finishIndex!=static_cast<int>(glass::effectiveFinish()))applyPickerAppearance(s);
                return TRUE;
            }
            if(id==FILTER&&(HIWORD(wp)==EN_SETFOCUS||HIWORD(wp)==EN_KILLFOCUS)){InvalidateRect(w,&s.searchFrame,FALSE);return TRUE;}
            if(id==FILTER&&HIWORD(wp)==EN_CHANGE&&s.list&&s.status&&s.path){
                // The worker owns the results until completion. Only update the clear button meanwhile.
                if(s.busy)layoutSearch(s);else fill(s);
                return TRUE;
            }
            if(id==CLEAR_SEARCH&&HIWORD(wp)==BN_CLICKED){clearSearchField(s.filter);return TRUE;}
            if(id==CAMPAIGN_FILTER&&HIWORD(wp)==CBN_SELCHANGE&&!s.busy){fill(s);return TRUE;}
            if(id==RESCAN&&!s.busy){start(s);return TRUE;}
            if(id==ADD_FOLDER&&!s.busy){auto path=folder(w);if(!path.empty()){s.roots.push_back(path);extraRoots.push_back(path);start(s);}return TRUE;}break;}
        case WM_NOTIFY:{auto*n=reinterpret_cast<NMHDR*>(lp);if(n->idFrom==LIST){
            if(n->code==NM_CUSTOMDRAW){SetWindowLongPtrW(w,DWLP_MSGRESULT,drawRow(s,*reinterpret_cast<NMLVCUSTOMDRAW*>(lp)));return TRUE;}
            if(n->code==LVN_ITEMCHANGED&&!s.populating){
                auto& item=*reinterpret_cast<NMLISTVIEW*>(lp);
                if((item.uChanged&LVIF_STATE) && ((item.uNewState^item.uOldState)&LVIS_SELECTED))
                    selection(s,(item.uNewState&LVIS_SELECTED)!=0);
                return TRUE;
            }
            if(n->code==NM_CLICK && !s.populating && !s.busy){
                // An already highlighted row emits no selection change, including clicks on a subitem.
                LVHITTESTINFO hit{};hit.pt=reinterpret_cast<NMITEMACTIVATE*>(lp)->ptAction;
                const int row=ListView_SubItemHitTest(s.list,&hit);
                if(row>=0 && row==selected(s))selection(s,true);
                return TRUE;
            }
            if(n->code==LVN_COLUMNCLICK && !s.busy && !s.populating){
                const int column=reinterpret_cast<NMLISTVIEW*>(lp)->iSubItem;
                if(column==0 || column==1 || column==3 || column==4){
                    s.descending=s.sortColumn==column?!s.descending:column>=3;
                    s.sortColumn=column;
                    orderSaves(s);
                    fill(s);
                    InvalidateRect(ListView_GetHeader(s.list),nullptr,FALSE);
                }
                return TRUE;
            }
            if(n->code==NM_DBLCLK){
                const int item=reinterpret_cast<NMITEMACTIVATE*>(lp)->iItem;
                if(!s.busy && item>=0 && item==selected(s))PostMessageW(w,WM_COMMAND,IDOK,0);
                return TRUE;
            }
            if(n->code==LVN_KEYDOWN&&reinterpret_cast<NMLVKEYDOWN*>(lp)->wVKey==VK_RETURN){PostMessageW(w,WM_COMMAND,IDOK,0);return TRUE;}
        }break;}
        case WM_SIZE:layout(s);return TRUE;
        case WM_GETMINMAXINFO:{auto*i=reinterpret_cast<MINMAXINFO*>(lp);MONITORINFO info{};info.cbSize=sizeof(info);
            bool known=GetMonitorInfoW(MonitorFromWindow(w,MONITOR_DEFAULTTONEAREST),&info)!=0;
            int width=s.scale(500),height=s.scale(410);
            if(known){width=std::min(width,(int)(info.rcWork.right-info.rcWork.left));height=std::min(height,(int)(info.rcWork.bottom-info.rcWork.top));}
            i->ptMinTrackSize={width,height};return TRUE;}
        case WM_DPICHANGED:{s.dpi=HIWORD(wp);auto*r=reinterpret_cast<RECT*>(lp);setFonts(s);SetWindowPos(w,nullptr,r->left,r->top,r->right-r->left,r->bottom-r->top,SWP_NOZORDER|SWP_NOACTIVATE);layout(s);return TRUE;}
        case WM_MEASUREITEM:{
            auto& item=*reinterpret_cast<MEASUREITEMSTRUCT*>(lp);
            if(item.CtlType==ODT_COMBOBOX&&item.CtlID==CAMPAIGN_FILTER){item.itemHeight=s.scale(24);return TRUE;}
            break;}
        case WM_DRAWITEM:{
            const auto& item=*reinterpret_cast<DRAWITEMSTRUCT*>(lp);
            if(item.CtlType==ODT_STATIC&&item.hwndItem==s.empty){drawEmpty(s,item);return TRUE;}
            if(item.CtlType==ODT_STATIC){drawCaption(s,item);return TRUE;}
            if(item.CtlType==ODT_COMBOBOX&&item.CtlID==CAMPAIGN_FILTER){drawCampaignItem(s,item);return TRUE;}
            if(item.CtlType==ODT_BUTTON&&item.CtlID==CLEAR_SEARCH){drawClearSearch(item,s.dpi);return TRUE;}
            if(item.CtlType==ODT_BUTTON){drawButton(s,item);return TRUE;}
            break;}
        case WM_CTLCOLORDLG:return (INT_PTR)g.bg;
        case WM_PAINT:{PAINTSTRUCT paint{};auto dc=BeginPaint(w,&paint);paintFrame(s,dc,paint.rcPaint);EndPaint(w,&paint);return TRUE;}
        case WM_CTLCOLORLISTBOX:{auto dc=(HDC)wp;SetTextColor(dc,Theme::text);SetBkColor(dc,Theme::input);return (INT_PTR)g.input;}
        case WM_CTLCOLORSTATIC:case WM_CTLCOLOREDIT:{auto dc=(HDC)wp;auto h=(HWND)lp;
            SetTextColor(dc,h==s.path||h==s.status||h==s.practiceHint||h==s.empty?Theme::muted:Theme::text);
            bool panel=h==s.status||((h==s.practiceTitle||h==s.practiceHint)&&s.stacked);
            SetBkColor(dc,h==s.filter?Theme::input:panel?Theme::panel:Theme::bg);
            return (INT_PTR)(h==s.filter?g.input:panel?g.panel:g.bg);}
        case WM_CLOSE:s.stop();EndDialog(w,IDCANCEL);return TRUE;
        case WM_DESTROY:KillTimer(w,1);s.stop();uiText.erase(s.status);uiText.erase(s.path);uiText.erase(s.empty);return TRUE;
        }
    }catch(const std::exception&e){if(p){p->stop();KillTimer(w,1);for(auto h:{p->refresh,p->add,p->filter,p->campaign})if(h)EnableWindow(h,TRUE);}localizedMessageBox(w,wide(e.what()),MB_OK|MB_ICONERROR);if(m==WM_INITDIALOG)EndDialog(w,IDCANCEL);return TRUE;}
    catch(...){if(p)p->stop();localizedMessageBox(w,L"搜索未完成，请重试。",MB_OK|MB_ICONERROR);if(m==WM_INITDIALOG)EndDialog(w,IDCANCEL);return TRUE;}
    return FALSE;
}
} // namespace save_picker

inline void chooseSave(){
    save_picker::State s;s.roots.push_back(saveFolder());if(!g.file.empty())s.roots.push_back(g.file.parent_path());s.roots.insert(s.roots.end(),save_picker::extraRoots.begin(),save_picker::extraRoots.end());
    // An empty, correctly aligned dialog template; controls are created at the current monitor DPI.
    struct alignas(DWORD) Template {DLGTEMPLATE dlg;WORD menu=0,windowClass=0,title=0;} t{};
    t.dlg.style=WS_POPUP|WS_CAPTION|WS_SYSMENU|WS_THICKFRAME|WS_CLIPCHILDREN|DS_MODALFRAME;t.dlg.dwExtendedStyle=WS_EX_CONTROLPARENT;t.dlg.cx=560;t.dlg.cy=370;
    INT_PTR result=DialogBoxIndirectParamW(GetModuleHandleW(nullptr),&t.dlg,g.win,save_picker::proc,(LPARAM)&s);
    if(result==-1)throw WinFailure(L"无法打开存档选择窗口："+winError());
    if(result==IDOK){if(s.chosenDemo)loadDemo(s.chosenDemo);else if(!s.choice.empty())loadDocument(s.choice);}
}
