// Exercise the real list, edit control, preview and history in a hidden window.
// Both inputs are read-only synthetic demos. Appearance tests use an isolated registry key.
#define wWinMain UnusedEditorGuiEntry
#include "../src/main.cpp"
#undef wWinMain
#include <cstring>
#include <iostream>

namespace {
int checks=0;
void check(bool ok,const char* description){
    ++checks;
    if(!ok)throw std::runtime_error(description);
}

void testInterfaceIcons(){
    using icons::Symbol;
    for(const int dpi : {96,144}){
        const int size=MulDiv(20,dpi,96), margin=4;
        glass::Dib image;
        check(image.size(nullptr,size+2*margin,size+2*margin),"Create a 32-bit icon test surface");
        const auto count=image.width*image.height;
        for(auto symbol : {Symbol::Economy,Symbol::Inventory,Symbol::People,Symbol::Globe,Symbol::Sliders,
                           Symbol::Review,Symbol::Archive,Symbol::Book,Symbol::Heart,Symbol::Reload,
                           Symbol::Folder,Symbol::Open,Symbol::Saves,Symbol::Undo,Symbol::Redo,Symbol::Search,
                           Symbol::Crown,Symbol::Pulse,Symbol::Arrow,Symbol::Document,Symbol::Wallet,Symbol::Coins,Symbol::Bolt,
                           Symbol::Star,Symbol::StarFilled,Symbol::Check,Symbol::Pencil}){
            std::fill_n(image.pixels,count,0x00ffffffu);
            icons::draw(image.dc,symbol,margin,margin,size,RGB(0,0,0));
            GdiFlush();
            int dark=0,partial=0,outside=0,upperLeft=0,upperRight=0;
            for(int y=0;y<image.height;++y)for(int x=0;x<image.width;++x){
                const int intensity=image.pixels[y*image.width+x]&255;
                if(intensity==255)continue;
                if(x<margin || y<margin || x>=margin+size || y>=margin+size)++outside;
                if(intensity>0 && intensity<255)++partial;
                if(intensity<96){
                    ++dark;
                    if(y<margin+size/4){
                        if(x<margin+size/2)++upperLeft;else ++upperRight;
                    }
                }
            }
            if(!dark || !partial || outside)
                std::cerr<<"Icon "<<static_cast<int>(symbol)<<" at "<<dpi<<" DPI: "<<dark<<" dark, "
                         <<partial<<" antialiased, "<<outside<<" pixels outside\n";
            check(dark>0 && partial>0 && outside==0,"Each scaled icon has solid ink and antialiased edges within its bounds");
            if(symbol==Symbol::Undo)check(upperLeft>0 && upperRight==0,"Undo's upper arrowhead points left");
            if(symbol==Symbol::Redo)check(upperRight>0 && upperLeft==0,"Redo mirrors the undo arrowhead");
        }
    }
}

void selectRow(const std::string& key){
    const auto row=std::find(g.rows.begin(),g.rows.end(),key);
    check(row!=g.rows.end(),"Requested row is visible");
    const int index=(int)(row-g.rows.begin());
    ListView_SetItemState(g.grid,index,LVIS_SELECTED|LVIS_FOCUSED,LVIS_SELECTED|LVIS_FOCUSED);
    check(g.selected==key,"Native row selection reaches the editor");
}

bool hostedClipboardAvailable(){
    // Only the disposable GitHub-hosted Windows VM owns a test clipboard.
    const char* environment=std::getenv("RUNNER_ENVIRONMENT");
    const char* actions=std::getenv("GITHUB_ACTIONS");
    return environment && std::string(environment)=="github-hosted" && actions && std::string(actions)=="true";
}

void testSponsorDialog() {
    using sponsor_text::Key;
    const int originalLanguage=i18n::language;
    struct alignas(DWORD) Template { DLGTEMPLATE dialog{}; WORD menu=0,cls=0,title=0; } form;
    form.dialog.style=WS_POPUP|WS_CAPTION|WS_SYSMENU|DS_MODALFRAME;
    auto shown=[](HWND control){ return (GetWindowLongPtrW(control,GWL_STYLE)&WS_VISIBLE)!=0; };
    for(int language=0;language<static_cast<int>(std::size(i18n::names));++language) {
        i18n::setLanguage(language);
        sponsor::State state{};
        HWND dialog=CreateDialogIndirectParamW(GetModuleHandleW(nullptr),&form.dialog,g.win,
                                               sponsor::proc,reinterpret_cast<LPARAM>(&state));
        check(dialog!=nullptr,"Create the support dialog for each app language");
        auto control=[&](int id){return GetDlgItem(dialog,id);};
        auto fits=[](HWND control,bool wrap) {
            RECT bounds{};GetClientRect(control,&bounds);
            HDC dc=GetDC(control);
            auto prev=SelectObject(dc,reinterpret_cast<HFONT>(SendMessageW(control,WM_GETFONT,0,0)));
            RECT text={0,0,bounds.right,bounds.bottom};
            auto caption=textOf(control);
            DrawTextW(dc,caption.c_str(),-1,&text,DT_CALCRECT|DT_NOPREFIX|(wrap?DT_WORDBREAK:DT_SINGLELINE));
            SelectObject(dc,prev);ReleaseDC(control,dc);
            if(text.right>bounds.right || text.bottom>bounds.bottom)
                std::cerr<<"Support layout: language "<<i18n::language<<", control "<<GetDlgCtrlID(control)
                         <<", text "<<text.right<<"x"<<text.bottom<<", area "
                         <<bounds.right<<"x"<<bounds.bottom<<'\n';
            return text.right<=bounds.right && text.bottom<=bounds.bottom;
        };
        check(textOf(dialog)==sponsor_text::get(Key::Title) && fits(control(sponsor::Heading),false),
              "The support window has a localized title that fits");
        check(fits(control(sponsor::Introduction),true),"The introduction fits the support dialog");
        check(SendMessageW(control(sponsor::FirstMethod),BM_GETCHECK,0,0)==BST_CHECKED,
              "The WeChat appreciation code is selected on first open");
        constexpr Key names[]={Key::WeChat,Key::PayPal,Key::USDT};
        constexpr Key hints[]={Key::ScanWeChat,Key::ScanPayPal,Key::ScanUSDT};
        constexpr int bitmapIds[]={204,206,207};
        constexpr int count=static_cast<int>(std::size(names));
        static_assert(count==sponsor::methodCount);
        for(int method=0;method<count;++method) {
            const auto& details=sponsor::methods[method];
            const bool scanOnly=names[method]==Key::WeChat, hasAddress=names[method]==Key::USDT;
            auto radio=control(sponsor::FirstMethod+method);
            check(GetNextDlgGroupItem(dialog,radio,FALSE)==control(sponsor::FirstMethod+(method+1)%count) &&
                  GetNextDlgGroupItem(dialog,radio,TRUE)==control(sponsor::FirstMethod+(method+count-1)%count),
                  "The keyboard radio group cycles through all three support methods");
            if(method)SendMessageW(radio,BM_CLICK,0,0);
            check(SendMessageW(radio,BM_GETCHECK,0,0)==BST_CHECKED &&
                  textOf(radio)==sponsor_text::get(names[method]) && fits(radio,false),
                  "A support method selects its correctly localized tab");
            check(textOf(control(sponsor::Hint))==sponsor_text::get(hints[method]) && fits(control(sponsor::Hint),true),
                  "The selected method shows its matching scan instructions");
            BITMAP qr{};
            check(GetObjectW(state.bitmap,sizeof(qr),&qr)==sizeof(qr) && qr.bmWidth>0 && qr.bmWidth==qr.bmHeight &&
                  details.bitmapId==bitmapIds[method] && (!scanOnly || qr.bmBitsPixel>=24),
                  "Each method loads its matching square bitmap, including the full-color appreciation code");
            check(shown(control(sponsor::Action))==!scanOnly && shown(control(sponsor::Address))==hasAddress,
                  "Only the current method's controls are available");
            const auto expectedPage=names[method]==Key::PayPal?sponsor::paypalUrl:nullptr;
            check(details.page==expectedPage,"Each web action targets its own payment page");
            const auto caption=scanOnly?L"":sponsor_text::get(hasAddress?Key::CopyAddress:Key::OpenPage);
            check(textOf(control(sponsor::Action))==caption && (scanOnly||fits(control(sponsor::Action),false)),
                  "The correct action fits in the current language");

            RECT frame{},client{};
            GetWindowRect(dialog,&frame);GetClientRect(dialog,&client);
            const int frameWidth=frame.right-frame.left-client.right;
            const int frameHeight=frame.bottom-frame.top-client.bottom;
            for(const SIZE workArea: {SIZE{430,315},SIZE{384,265}}){
                SetWindowPos(dialog,nullptr,0,0,state.scale(workArea.cx)+frameWidth,
                             state.scale(workArea.cy)+frameHeight,SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE);
                RECT viewport{};GetClientRect(dialog,&viewport);
                MapWindowPoints(dialog,nullptr,reinterpret_cast<POINT*>(&viewport),2);
                std::vector<RECT> visible;
                bool separate=true;
                for(HWND child=GetWindow(dialog,GW_CHILD);child;child=GetWindow(child,GW_HWNDNEXT)){
                    if(!shown(child))continue;
                    RECT area{};GetWindowRect(child,&area);
                    separate=separate && area.right>area.left && area.bottom>area.top &&
                             area.left>=viewport.left && area.top>=viewport.top &&
                             area.right<=viewport.right && area.bottom<=viewport.bottom;
                    for(const auto& prior:visible){
                        RECT overlap{};if(IntersectRect(&overlap,&area,&prior))separate=false;
                    }
                    visible.push_back(area);
                }
                check(separate && fits(radio,false) && fits(control(sponsor::Hint),true) &&
                      (scanOnly||fits(control(sponsor::Action),false)),
                      "Short work areas keep the instructions and every visible control distinct and in bounds");
            }
            SetWindowPos(dialog,nullptr,0,0,frame.right-frame.left,frame.bottom-frame.top,
                         SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE);
            check(shown(control(sponsor::MethodName)),"The method heading returns when the dialog regains height");
        }
        const auto hint=textOf(control(sponsor::Hint));
        check(textOf(control(sponsor::Address))==L"TXE2VuxUSFsenJvmz3Z8oSm7dqPLAUWfRE" &&
              (GetWindowLongPtrW(control(sponsor::Address),GWL_STYLE)&ES_READONLY) &&
              hint.find(L"USDT")!=hint.npos && hint.find(L"TRC20")!=hint.npos && hint.find(L"TRON")!=hint.npos,
              "USDT always presents a read-only TRON address with the correct network");
        RECT client{},frame{};
        GetClientRect(dialog,&client);GetWindowRect(dialog,&frame);
        SetWindowPos(dialog,nullptr,0,0,state.scale(460)+frame.right-frame.left-client.right,
                     state.scale(325)+frame.bottom-frame.top-client.bottom,SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE);
        check(fits(control(sponsor::Heading),false) && fits(control(sponsor::Introduction),true) &&
              fits(control(sponsor::Hint),true) && fits(control(sponsor::Action),false),
              "Compact support dialog fits its title, introduction, network and copy action");
        HWND address=control(sponsor::Address);
        RECT addressBounds{};GetClientRect(address,&addressBounds);
        LRESULT last=SendMessageW(address,EM_POSFROMCHAR,GetWindowTextLengthW(address)-1,0);
        check(last!=-1 && LOWORD(last)<addressBounds.right && HIWORD(last)<addressBounds.bottom,
              "The final character of the compact receiving address stays in view");
        if(language==0 && hostedClipboardAvailable()) {
            SendMessageW(control(sponsor::Action),BM_CLICK,0,0);
            check(textOf(control(sponsor::Action))==sponsor_text::get(Key::Copied) && OpenClipboard(dialog),
                  "Copy address writes to the hosted runner clipboard");
            auto data=GetClipboardData(CF_UNICODETEXT);
            const auto* copied=data?static_cast<const wchar_t*>(GlobalLock(data)):nullptr;
            const bool correct=copied && textOf(control(sponsor::Address))==copied;
            if(copied)GlobalUnlock(data);
            CloseClipboard();
            check(correct,"The clipboard exactly matches the displayed TRON address");
            std::cout<<"PASS: support address copied and verified on the hosted Windows clipboard\n";
        }else if(language==0){
            std::cout<<"SKIP: live clipboard check reserved for a GitHub-hosted Windows runner\n";
        }
        SendMessageW(control(sponsor::FirstMethod),BM_CLICK,0,0);
        check(!shown(control(sponsor::Action)) && !shown(control(sponsor::Address)),
              "Returning to the WeChat appreciation code hides the previous address and action");
        DestroyWindow(dialog);
    }
    i18n::setLanguage(originalLanguage);
}

void testResourceCards(){
    const int oldLanguage=i18n::language;
    i18n::setLanguage(0);
    navigate(0);
    loadDocumentBytes(demo::bytes(demo::neutralLens),{},demo::neutralLens);
    const auto original=g.doc->original;
    const auto card=resourceCard(1);
    check(card.enabled && card.amount==L"4" && card.fraction && std::abs(*card.fraction-4./15.)<1e-6 &&
          !card.outside && !card.changed && card.detail.find(L"0 – 15")!=std::wstring::npos,
          "The Neutral Lens resource card uses its saved bounds");
    check(textOf(ctl(RESOURCE_FIRST+1)).find(L"Ctrl+2")!=std::wstring::npos,"Cards expose the keyboard shortcut as a native button label");
    command(RESOURCE_FIRST+1,BN_CLICKED);
    check(g.selected==lensBudget && GetFocus()==g.edit && SendMessageW(g.edit,EM_GETSEL,0,0)==MAKELONG(0,1) &&
          pending().empty(),"A card selects its field and focuses the whole number");
    SetWindowTextW(g.edit,L"12");
    check(handleEditorShortcut('2',g.edit) && g.editingDirty && pending().empty() && textOf(g.edit)==L"12",
          "Reselecting the same resource keeps the uncommitted draft");
    check(handleEditorShortcut('3',g.edit) && g.selected==lensStress && pending().at(lensBudget)=="12" &&
          resourceCard(1).changed && resourceCard(1).secondary.find(L"4")!=std::wstring::npos,
          "Changing cards stages the old draft and shows the original value");
    SetWindowTextW(g.search,L"no.such.field");
    check(g.rows.empty() && focusResource(1) && !g.rows.empty() && g.selected==lensBudget && textOf(g.search).empty(),
          "A resource remains reachable after a search with no matches");
    command(FILTER_CHANGED,0);
    check(g.changedOnly && focusResource(0) && !g.changedOnly && g.selected==lensWealth,"Resource selection can leave pending-only filtering");
    navigate(4);
    SetWindowTextW(g.search,L"TV_Budget_Max");
    check(handleEditorShortcut('2',g.search) && g.tab==0 && g.selected==lensBudget && g.pages[4].query==L"TV_Budget_Max",
          "Ctrl+2 works across edit pages and preserves the previous search");
    SetWindowTextW(g.edit,L"25");
    check(applyInput() && resourceCard(1).outside && resourceCard(1).fraction==1.0 && resourceCard(1).amount==L"25",
          "A value outside the HUD range stays visible without overflowing the progress track");
    navigate(5);
    check(!handleEditorShortcut('1',g.grid) && g.tab==5 && g.doc->original==original,"Shortcuts do not leave review or write the save");

    const std::string partial=R"({"currentStoryPack":"StoryPack_Stories_NeutralLens","variables":"Variable={['MediaStory.TV_Budget']=3,['MediaStory.TV_Budget_Min']=3,['MediaStory.TV_Budget_Max']=3}"})";
    loadDocumentBytes(partial,{},0);
    check(!resourceCard(1).fraction && !resourceCard(0).enabled && !IsWindowEnabled(ctl(RESOURCE_FIRST)) &&
          !focusResource(0) && g.selected==lensBudget,"Equal endpoints have no track, missing fields have no action");

    loadDocumentBytes(demo::bytes(demo::rizia),{},demo::rizia);
    g.autoCap=true;
    check(focusResource(2),"Rizia energy can be selected from the card");
    SetWindowTextW(g.edit,L"90");
    check(applyInput() && resourceCard(2).linked && resourceCard(2).fraction==1.0 && !resourceCard(2).outside,
          "A linked cap is reflected in the Rizia stock meter");
    command(AUTOCAP,0);
    check(!resourceCard(2).linked && resourceCard(2).outside,"A cap conflict is visible when synchronization is disabled");
    command(AUTOCAP,0);

    loadDocumentBytes(demo::bytes(demo::sordland),{},demo::sordland);
    check(resourceCard(0).fraction.has_value() && !resourceCard(2).fraction,
          "The raw Sordland economy score has no speculative percentage");
    navigate(4);
    const int count=ListView_GetItemCount(g.grid);
    const int row=count/2;
    selectRow(g.rows.at(row));
    ListView_EnsureVisible(g.grid,row,FALSE);
    const int top=ListView_GetTopIndex(g.grid);
    const auto originalRows=g.rows;
    check((GetWindowLongPtrW(g.grid,GWL_STYLE)&LVS_OWNERDATA)!=0,"The workspace uses a virtual report view");
    const auto* field=g.doc->find(g.selected);
    if(field->is_bool)command(g.boolValue?BOOL_FALSE:BOOL_TRUE,0);
    else SetWindowTextW(g.edit,field->value=="12"?L"13":L"12");
    check(applyInput() && pending().count(g.selected),"A filtered-list edit is staged");
    check(g.rows==originalRows && count==ListView_GetItemCount(g.grid) &&
          ListView_GetNextItem(g.grid,-1,LVNI_SELECTED)==row && top==ListView_GetTopIndex(g.grid),
          "Staging one value preserves the native selection, row order and exact scroll position");
    i18n::setLanguage(oldLanguage);
    loadDocumentBytes(original,{},demo::neutralLens);
    navigate(0);
}

void testWorkspaceComparison(){
    const int language=i18n::language;
    RECT original{};GetWindowRect(g.win,&original);
    // The hidden window may be wider than a hosted runner's virtual desktop.
    // Skip the default tracking limit for this resize only. WM_SIZE still
    // lays out the real controls using the actual client area and DPI.
    const int width=px(1280),height=px(900);
    RECT resized{};
    check(SetWindowPos(g.win,nullptr,0,0,width,height,
                       SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE|SWP_NOSENDCHANGING) &&
          GetWindowRect(g.win,&resized) && resized.right-resized.left==width && resized.bottom-resized.top==height,
          "The hidden editor reaches the requested wide window size");
    navigate(0);
    loadDocumentBytes(demo::bytes(demo::rizia),{},demo::rizia);
    const auto bytes=g.doc->original;
    const auto area=workspaceGeometry();
    check(area.splitResources && area.comparison() && area.inspectorY()==area.headerBottom,
          "Resource selection and editing share the top of the wide workspace");
    check(focusResource(0),"Select the demo budget for comparison");
    SetWindowTextW(g.edit,L"42");
    check(g.editingDirty && selectedValues().after==L"—" && pending().empty(),
          "Typing alone never presents a draft as a staged value");
    SendMessageW(g.edit,WM_KEYDOWN,VK_RETURN,0);
    check(!g.editingDirty && selectedValues().before==L"10" && selectedValues().after==L"42" &&
          textOf(g.comparison)==selectedValues().description() && g.noticeText==L"已应用，待保存",
          "Enter updates the visible comparison, its accessible text and the unsaved status");
    check(textOf(g.notice)==tr(g.noticeText),"The status control uses the active language");
    const auto key=g.selected;
    command(FILTER_CHANGED,BN_CLICKED);
    SetWindowTextW(g.search,L"not-a-match");
    auto shown=[](HWND child){return (GetWindowLongPtrW(child,GWL_STYLE)&WS_VISIBLE)!=0;};
    check(g.rows.empty() && shown(ctl(CLEAR_FILTERS)) && !shown(g.edit) && !shown(g.comparison),
          "An empty filtered list replaces inactive editing controls with a clear action");
    RECT action{};GetWindowRect(ctl(CLEAR_FILTERS),&action);
    POINT hit{(action.left+action.right)/2,(action.top+action.bottom)/2};
    ScreenToClient(g.win,&hit);
    check(ChildWindowFromPointEx(g.win,hit,CWP_SKIPINVISIBLE|CWP_SKIPDISABLED)==ctl(CLEAR_FILTERS),
          "The empty-state clear action receives pointer input above the native list");
    command(CLEAR_FILTERS,BN_CLICKED);
    check(!g.changedOnly && textOf(g.search).empty() && !shown(ctl(CLEAR_FILTERS)) &&
          g.selected==key && GetFocus()==g.grid && pending().at(key)=="42" && shown(g.comparison),
          "Clearing filters restores the selected row and leaves pending edits intact");
    navigate(5);
    check(selectedValues().after==L"42" && textOf(g.comparison)==selectedValues().description() &&
          g.doc->original==bytes,"Review compares the actual save values without touching the source");
    navigate(0);
    command(UNDOONE,BN_CLICKED);
    i18n::setLanguage(language);
    SetWindowPos(g.win,nullptr,0,0,original.right-original.left,original.bottom-original.top,SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE);
}

void testVirtualWorkspace(){
    const auto language=i18n::language;
    i18n::setLanguage(2);
    std::string bytes=R"({"currentStoryPack":"StoryPack_Main","variables":"Variable={['BaseGame.ZuluFlag']=false)";
    for(int i=0;i<4095;++i)
        bytes+=",['BaseGame.Sample"+std::to_string(10000+i)+"']="+std::to_string(i);
    bytes+=R"(}"})";
    loadDocumentBytes(bytes,{},0);
    navigate(4);
    const auto cell=[](int row,int col){
        wchar_t value[256]{};
        LVITEMW item{};item.mask=LVIF_TEXT;item.iItem=row;item.iSubItem=col;
        item.pszText=value;item.cchTextMax=static_cast<int>(std::size(value));
        check(ListView_GetItem(g.grid,&item),"Native report view can retrieve a virtual cell for accessibility");
        return std::wstring(value);
    };
    check(g.rows.size()==4096 && ListView_GetItemCount(g.grid)==4096 && g.captions.size()<128,
          "Opening a long advanced view leaves off-screen titles unformatted");
    check(cell(4094,0)==L"Sample14094" && cell(4094,1)==L"4094" && cell(4094,2)==L"—" &&
          cell(4094,3)==tr(L"数值"),"An off-screen numeric field has all four native cell values");
    SetFocus(g.grid);
    SendMessageW(g.grid,WM_CHAR,L'z',1);
    check(g.selected=="BaseGame.ZuluFlag" && cell(4095,1)==L"No","Typing a prefix jumps to a distant boolean field");
    command(BOOL_TRUE,BN_CLICKED);
    check(applyInput() && cell(4095,2)==L"Yes","A staged boolean is visible immediately");
    SetWindowTextW(g.search,L"sample14094");
    check(g.rows.size()==1 && cell(0,0)==L"Sample14094" && cell(0,1)==L"4094" && cell(0,2)==L"—",
          "Filtering reuses the correct values at row zero");
    SetWindowTextW(g.search,L"Zulu");
    check(g.rows.size()==1 && cell(0,1)==L"No" && cell(0,2)==L"Yes",
          "A replacement result of the same size has no stale cells");
    SetWindowTextW(g.search,L"");
    check(ListView_GetNextItem(g.grid,-1,LVNI_SELECTED)==4095 && cell(4095,2)==L"Yes",
          "Clearing a search restores the preferred field at the end of a long list");
    navigate(5);
    check(ListView_GetItemCount(g.grid)==1 && cell(0,0)==L"ZuluFlag" && cell(0,2)==L"Yes",
          "Review serves the current effective value through the same native provider");
    command(HISTORY_UNDO,0);
    check(!ListView_GetItemCount(g.grid) && pending().empty(),"Undo leaves an empty native review");
    command(HISTORY_REDO,0);
    check(cell(0,2)==L"Yes","Redo restores the virtual review");
    i18n::setLanguage(language);
    loadDocumentBytes(demo::bytes(demo::sordland),{},demo::sordland);
    navigate(0);
}

void testNeutralLensPatch2(){
    const int language=i18n::language;
    const auto bytes=demo::bytes(demo::neutralLens);
    const std::string reports="MediaStory.CorrespondentFeedback_ScoreReports_Enabled";
    const std::string romance="MediaStory.Turn3_Admit_PastRelationship";
    const std::string truth="MediaStory.Compass_Truth",edge="MediaStory.Compass_Edge";
    const std::set<std::string> added{reports,romance,truth,edge};
    const auto demoDoc=rizia::Document::parse(bytes);
    for(const auto& def:neutralLensDefs)
        check(demoDoc.find(def.key)!=nullptr,"Every common Neutral Lens field has a practice value");
    for(int lang:{0,1,2}){
        i18n::setLanguage(lang);
        loadDocumentBytes(bytes,{},demo::neutralLens);
        for(int page:{1,2,3,4}){
            navigate(page);
            SetWindowTextW(g.search,lang==0?L"补丁2":lang==1?L"補丁2":L"Build 220");
            std::set<std::string> expected;
            for(const auto& key:added)if(page==4 || definition(key)->tab==page)expected.insert(key);
            check(std::set<std::string>(g.rows.begin(),g.rows.end())==expected && g.rows.size()==expected.size(),
                  "Patch 2 search respects the category and excludes the original scores and X/Y coordinates");
        }
        for(const auto& [query,key]:std::initializer_list<std::pair<const wchar_t*,std::string>>{
            {L"收视率","MediaStory.TV_Rating"},{L"收视红线","MediaStory.TV_Rating_DangerThreshold"},
            {L"雷娜塔复职","MediaStory.Renata_Reinstated"},{L"赞助合同","MediaStory.Sponsorship_DealCount"},
            {L"磁带","MediaStory.Turn03_AN_TapeSupply"},{L"峰会评分","MediaStory.Summit_Rating"},
            {L"记者评分",reports},{L"旧情",romance},{L"compass truth",truth},{L"compass edge",edge}}){
            SetWindowTextW(g.search,query);
            check(g.rows==std::vector<std::string>{key} && g.selected==key,"DLC search locates one matching field");
        }
        check(pending().empty(),"DLC search leaves values untouched");
    }
    i18n::setLanguage(0);
    loadDocumentBytes(bytes,{},demo::neutralLens);
    navigate(4);
    SetWindowTextW(g.search,L"Patch 2");
    for(const auto& key:added){
        selectRow(key);
        if(key==reports || key==romance){
            check(g.doc->find(key)->is_bool && !g.boolValue,"Both Patch 2 flags start off in the example");
            command(BOOL_TRUE,BN_CLICKED);
        }else{
            check(!g.doc->find(key)->is_bool,"Compass scores use numeric controls");
            SetWindowTextW(g.edit,key==truth?L"-7":L"9");
        }
        check(applyInput(),"Stage a single Patch 2 value");
    }
    navigate(5);
    const std::map<std::string,std::string> edits{{reports,"true"},{romance,"true"},{truth,"-7"},{edge,"9"}};
    check(g.review==edits,"Review contains only the four new values");
    const auto reopened=rizia::Document::parse(g.doc->render(g.review));
    for(const auto& field:demoDoc.fields){
        const auto* actual=reopened.find(field.key);
        const auto changed=edits.find(field.key);
        check(actual && actual->value==(changed==edits.end()?field.value:changed->second),
              "Reopening preserves unrelated fields including original season scores and compass positions");
    }
    const std::string legacy=R"({"currentStoryPack":"StoryPack_Stories_NeutralLens","variables":"Variable={['MediaStory.Ilias_Truth']=34,['MediaStoryUI.Compass_Player_X']=0}"})";
    loadDocumentBytes(legacy,{},0);
    navigate(4);
    SetWindowTextW(g.search,L"Build 220");
    check(g.rows.empty() && pending().empty() && g.doc->render({})==legacy,"Old saves never acquire missing fields");
    i18n::setLanguage(language);
}

void testNeutralLens(){
    const auto bytes=demo::bytes(demo::neutralLens);
    const auto language=i18n::language;
    i18n::setLanguage(0);
    loadDocumentBytes(bytes,{},demo::neutralLens);
    check(g.doc->story==rizia::kNeutralLensStory && documentTitle().find(L"The Neutral Lens")!=std::wstring::npos,
          "The embedded practice save opens with its own campaign");
    // Check the smaller of the two expanded navigation widths with the
    // same icon inset and right padding used by drawButtonFace.
    WorkspaceGeometry narrow{};
    narrow.rail=174;
    const int available=px(navigationRail(narrow).controlsWidth())-px(42)-px(5);
    for(int lang=0;lang<static_cast<int>(std::size(i18n::names));++lang){
        i18n::setLanguage(lang);
        fonts();
        const auto title=tr(pageTitle(1));
        auto dc=GetDC(g.win);
        const int width=std::max(typography::width(dc,g.font,title),typography::width(dc,g.emphasis,title));
        ReleaseDC(g.win,dc);
        check(width>0 && width<=available,"The TV ratings label fits the expanded rail when active and inactive");
    }
    i18n::setLanguage(0);
    fonts();
    for(int page=0;page<4;++page){
        navigate(page);
        check(!g.rows.empty() && textOf(ctl(NAV_BASE+page))==tr(pageTitle(page)),
              "DLC campaign pages contain their editable fields");
        for(const auto& key:g.rows)check(definition(key) && definition(key)->tab==page,"DLC fields match the tab");
    }
    navigate(0);
    check(!(GetWindowLongPtrW(ctl(AUTOCAP),GWL_STYLE)&WS_VISIBLE) &&
          IsWindowEnabled(ctl(PRESET99)) && IsWindowEnabled(ctl(PRESET999)),
          "DLC offers its own budget and stress actions");
    selectRow("MediaStory.Ilias_PersonalWealth");
    SetWindowTextW(g.edit,L"5");
    check(applyInput() && effective("MediaStory.Ilias_PersonalWealth")=="5","DLC wealth can be edited");
    navigate(4);
    selectRow("MediaStory.TV_Budget_Max");
    SetWindowTextW(g.edit,L"13");
    check(applyInput(),"Edit a saved DLC budget ceiling");
    navigate(0);
    preset(99);preset(999);
    check(effective("MediaStory.TV_Budget")=="13" && effective("MediaStory.Ilias_Stress")=="0" &&
          linkedCapChanges().empty(),"DLC actions use the effective saved bounds independently");
    navigate(4);
    selectRow("MediaStorySetup.IsPrologueCompleted");
    check(g.doc->find(g.selected)->is_bool,"DLC advanced page exposes a setup switch");
    navigate(5);
    const auto changes=preparedChanges();
    check(g.review==changes && changes.size()==4,"DLC review shows the exact four changed fields");
    const auto patch=rizia::serializePatch(changes,g.doc->story);
    loadDocumentBytes(bytes,{},demo::neutralLens);
    importPatch(patch);
    check(g.tab==5 && pending()==changes && g.doc->original==bytes,"DLC patch imports into the practice save without writing it");
    const std::string partial=R"({"currentStoryPack":"StoryPack_Stories_NeutralLens","variables":"Variable={['MediaStory.TV_Budget']=3,['MediaStory.Ilias_Stress']=8}"})";
    loadDocumentBytes(partial,{},0);
    navigate(0);
    check(!IsWindowEnabled(ctl(PRESET99)) && !IsWindowEnabled(ctl(PRESET999)),"Missing DLC bounds disable their presets");
    preset(99);preset(999);
    check(pending().empty(),"DLC presets cannot materialize a missing field");
    selectRow(lensBudget);
    check(textOf(g.valueLabel).find(L"—")!=std::wstring::npos &&
          textOf(g.desc).find(L"存档未提供可用的 HUD 范围。")!=std::wstring::npos,
          "Missing limits have an explicit explanation and no invented defaults");

    const std::string custom=R"({"currentStoryPack":"StoryPack_Stories_NeutralLens","variables":"Variable={['MediaStory.TV_Budget']=16,['MediaStory.TV_Budget_Min']=3,['MediaStory.TV_Budget_Max']=15,['MediaStory.Ilias_PersonalWealth']=5,['MediaStory.Ilias_PersonalWealth_Max']=21,['MediaStory.Ilias_Stress']=9,['MediaStory.Ilias_Stress_Min']=4}"})";
    loadDocumentBytes(custom,{},0);
    selectRow(lensBudget);
    check(textOf(g.valueLabel).find(L"3 – 15")!=std::wstring::npos &&
          textOf(g.desc).find(L"此数值超出了当前 HUD 范围。")!=std::wstring::npos,
          "An already out-of-range TV budget displays the actual limits without editing the file");
    SetWindowTextW(g.edit,L"12");
    check(textOf(g.desc).find(L"超出")==std::wstring::npos,"The hint clears when an in-range draft is entered");
    SetWindowTextW(g.edit,L"30");
    check(textOf(g.desc).find(L"超出")!=std::wstring::npos && applyInput(),
          "The hint follows an out-of-range draft without blocking the edit");
    navigate(4);selectRow("MediaStory.TV_Budget_Max");
    SetWindowTextW(g.edit,L"35");check(applyInput(),"Stage a custom budget maximum");
    selectRow(lensBudget);
    check(textOf(g.valueLabel).find(L"3 – 35")!=std::wstring::npos &&
          textOf(g.desc).find(L"超出")==std::wstring::npos &&
          textOf(g.desc).find(L"待保存")!=std::wstring::npos && textOf(g.desc).find(wide(lensBudget))!=std::wstring::npos,
          "Advanced editor explains pending limits, preserves raw key, and accepts the new range");
    preset(99);
    check(effective(lensBudget)=="35" && g.doc->original==custom,"Budget preset uses the same staged maximum as the inspector");
    selectRow(lensStress);
    check(textOf(g.valueLabel).find(L"≥ 4")!=std::wstring::npos && IsWindowEnabled(ctl(PRESET999)),
          "Only the known stress floor appears and its preset remains available");
    for(int lang=0;lang<11;++lang){
        i18n::setLanguage(lang);
        selectRow(lensBudget);selectRow(lensWealth);
        check(textOf(g.valueLabel)==tr(L"新值")+L"  ·  "+tr(L"范围")+L" ≤ 21",
              "All languages show the actual single-sided wealth range beside the input");
    }
    i18n::setLanguage(0);
    const std::string invalid=R"({"currentStoryPack":"StoryPack_Stories_NeutralLens","variables":"Variable={['MediaStory.TV_Budget']=5,['MediaStory.TV_Budget_Min']=12,['MediaStory.TV_Budget_Max']=9,['MediaStory.Ilias_Stress']=4,['MediaStory.Ilias_Stress_Min']=false,['MediaStory.Ilias_Stress_Max']=6.5,['MediaStory.Ilias_PersonalWealth']=7,['MediaStory.Ilias_PersonalWealth_Min']=2,['MediaStory.Ilias_PersonalWealth_Max']=9999999999}"})";
    loadDocumentBytes(invalid,{},0);navigate(0);selectRow(lensBudget);
    check(!IsWindowEnabled(ctl(PRESET99)) && textOf(g.desc).find(L"下限高于上限")!=std::wstring::npos &&
          textOf(g.valueLabel).find(L"—")!=std::wstring::npos,"Inverted limits disable the preset and do not imply a valid range");
    selectRow(lensStress);
    check(!IsWindowEnabled(ctl(PRESET999)) && textOf(g.valueLabel).find(L"—")!=std::wstring::npos,
          "Boolean or fractional bounds are not advertised as integer targets");
    selectRow(lensWealth);
    check(textOf(g.valueLabel).find(L"≥ 2")!=std::wstring::npos,"An overflowing bound cannot hide the other valid endpoint");
    preset(99);preset(999);
    check(pending().empty() && g.doc->original==invalid,"Unavailable presets leave drafts, source and history alone");
    navigate(4); selectRow("MediaStory.TV_Budget_Min");
    SetWindowTextW(g.edit,L"6");check(applyInput(),"Repair an inverted range in the advanced editor");
    selectRow(lensBudget);check(IsWindowEnabled(ctl(PRESET99)) && textOf(g.valueLabel).find(L"6 – 9")!=std::wstring::npos,
                               "Repairing the range immediately restores the preset");
    i18n::setLanguage(language);
}

void testSaveQueries() {
    rizia::discovery::Save snapshot;
    snapshot.story="StoryPack_Rizia";snapshot.turn="3";snapshot.campaignName="North Palace";
    snapshot.path=L"Autosave_13-10-2025.json";
    auto matches=[&](const wchar_t* input){
        return save_picker::matchesSave(snapshot,save_picker::parseSaveQuery(input),save_picker::saveSlot(snapshot.path.filename().wstring()));
    };
    check(matches(L"pALAcE　Rizia north") && matches(L"13-10-2025"),"Combine save metadata words and preserve a dated filename");
    check(matches(L"里奇亚 自动 回合 3") && matches(L"Rizia turn3") && matches(L"3"),"Find an autosave at the requested turn");
    auto matchesAt=[&](const wchar_t* input,const wchar_t* modified=L"2031-08-24  16:09:32"){
        snapshot.modifiedText=modified;
        return matches(input);
    };
    check(matchesAt(L"2031-08") && matchesAt(L"2031-08-24") && matchesAt(L"16:09") && matchesAt(L"16:09:32"),
          "Search for the displayed modification month, date, minute, or second");
    check(matchesAt(L"2031-08-24  16:09:32") && matchesAt(L"Rizia north turn 3 16:09"),
          "Combine modification time with campaign, file details and turn");
    check(!matchesAt(L"2031-09") && !matchesAt(L"2031-08-25") && !matchesAt(L"09:32") && !matchesAt(L"16:09:33") &&
          !matchesAt(L"Sordland 16:09") && !matchesAt(L"turn 24 16:09"),
          "Reject a different date, clock time, campaign, or turn");
    check(!matchesAt(L"24") && !matchesAt(L"16") && matchesAt(L"2031"),
          "A year finds the timestamp while short numeric queries retain their old meaning");
    check(!matchesAt(L"16:09",L"") && !matchesAt(L"2031-08-24",L"未知时间") &&
          matchesAt(L"13-10-2025",L"") && matchesAt(L"turn 3",L""),
          "Missing timestamps preserve filename and turn searches");
    snapshot.modifiedText.clear();
    check(matches(L"第3回合") && matches(L"里奇亚 第 3 回合") && !matches(L"第13回合"),"Recognize Chinese ordinal turn phrases");
    check(!matches(L"Sordland turn 3") && matches(L"13") && !matches(L"turn 13"),"Only explicit turn queries ignore filename digits");
    snapshot.turn="13";snapshot.path=L"ManualSave_03-10-2025.json";
    check(matches(L"手动 回合13") && !matches(L"自动") && !matches(L"turn 3") && !matches(L"3"),"Manual save and exact turn remain distinct");
    const int language=i18n::language;
    for(int i=0;i<11;++i) {
        i18n::setLanguage(i);
        auto localized=tr(L"手动存档")+L" "+tr(L"回合")+L" 13";
        check(matches(localized.c_str()),"Localized turn and manual save type match in each interface language");
    }
    i18n::setLanguage(language);
    snapshot.path=L"My-Autosave.json";
    check(!matches(L"自动"),"A renamed file is not classified as a game autosave");
    snapshot.path=L"TurnSave_20241121.json";
    check(matches(L"回合存档 2024") && matches(L"20241121") && !matches(L"3"),"Compact filename dates and turn slot aliases remain searchable");
    snapshot.path=L"Active_20241121.json";
    check(matches(L"当前") && !matches(L"自动") && !matches(L"回合存档"),"Active slots remain distinct from auto and turn saves");
    for(const auto* filename:{L"AUTOSAVE_2024.json",L"ManualSave.json",L"TurnSave_01.json",L"FinalSave_01.json",L"Active_01.json"}){
        const auto* kind=save_picker::saveSlot(filename);
        check(kind && save_picker::saveSubtitle(kind,L"") == tr(kind->label) &&
              save_picker::saveSubtitle(kind,L"Palace") == tr(kind->label)+L" · Palace","Known save slots retain type and optional campaign name");
    }
    for(const auto* custom:{L"My-Autosave.json",L"Auto-save_01.json",L"Autosave.custom.json"}) {
        const auto* kind=save_picker::saveSlot(custom);
        check(!kind && save_picker::saveSubtitle(kind,L"Palace")==L"Palace" &&
              save_picker::saveSubtitle(kind,L"").empty(),"Custom save filenames preserve their original subtitle");
    }
    i18n::setLanguage(8);
    snapshot.campaignName=u8"São João";
    snapshot.path=L"Autosave_Palácio.json";
    check(matches(L"sao PALACIO joa\u0303o") && !matches(L"sao palacio turn 3"),
          "Accentless and decomposed words match across a Portuguese campaign and filename, with exact turn filtering");
    snapshot.campaignName=u8"Май ガイド";
    check(matches(L"Май ガイド") && !matches(L"Маи") && !matches(L"カイド"),
          "Latin accent handling keeps Cyrillic breve and Japanese voicing distinct");
    snapshot.story=rizia::kNeutralLensStory;
    snapshot.path=L"Autosave_Morning.json";
    snapshot.campaignName="Morning";
    snapshot.turn="3";
    check(matches(L"TNL") && matches(L"tnl") && matches(L"tNl Autosave turn 3"),
          "Find a Neutral Lens save by its campaign abbreviation, slot and turn");
    check(!matches(L"TNL ManualSave") && !matches(L"TNL turn 4"),
          "The Neutral Lens abbreviation keeps slot and turn filters active");
    for(const auto* story:{"StoryPack_Main","StoryPack_Rizia"}){
        snapshot.story=story;
        check(!matches(L"TNL"),"Other campaigns with the same filename do not acquire the Neutral Lens alias");
    }
    snapshot.campaignName="TNL practice";
    check(matches(L"TNL"),"An explicit campaign name remains searchable in another story");
    snapshot.campaignName="Morning";
    snapshot.path=L"ManualSave_TNL.json";
    check(matches(L"TNL"),"An explicit filename remains searchable in another story");
    i18n::setLanguage(language);
}

void beginPickerScan(save_picker::State& picker) {
    struct alignas(DWORD) Template { DLGTEMPLATE dialog{}; WORD menu=0,cls=0,title=0; } form;
    form.dialog.style=WS_POPUP|WS_CAPTION|DS_MODALFRAME;
    HWND window=CreateDialogIndirectParamW(GetModuleHandleW(nullptr),&form.dialog,g.win,
                                           save_picker::proc,reinterpret_cast<LPARAM>(&picker));
    check(window && GetFocus()==picker.filter,"The save picker opens ready for typing");
    MSG start{};
    check(PeekMessageW(&start,window,save_picker::START_SCAN,save_picker::START_SCAN,PM_REMOVE),
          "The picker queues its initial scan");
    DispatchMessageW(&start);
}

void finishPickerScan(save_picker::State& picker) {
    // Deliver completion deterministically even when the synthetic directory scans instantly.
    picker.worker.join();
    SendMessageW(picker.win,WM_TIMER,1,0);
}

void testPickerSearchWhileScanning(const fs::path& sample) {
    save_picker::State picker;
    picker.roots={sample.parent_path()};
    beginPickerScan(picker);
    check(picker.busy && IsWindowEnabled(picker.filter) && GetFocus()==picker.filter,
          "Starting the scan keeps the search box enabled and focused");
    for(wchar_t c:sample.stem().wstring())SendMessageW(GetFocus(),WM_CHAR,c,1);
    check(textOf(picker.filter)==sample.stem().wstring() && ListView_GetItemCount(picker.list)==0,
          "Typing during the scan records the query without exposing partial results");
    SetFocus(picker.campaign);
    finishPickerScan(picker);
    check(!picker.busy && GetFocus()==picker.campaign && picker.rows.size()==1 &&
          picker.result.saves[picker.rows.front()].path.filename()==sample.filename(),
          "The first results use the typed query and preserve the new focus");
    SendMessageW(picker.win,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(picker.searchFrame.left+picker.scale(12),
                 (picker.searchFrame.top+picker.searchFrame.bottom)/2));
    check(GetFocus()==picker.filter && textOf(picker.filter)==sample.stem().wstring(),
          "Clicking the picker magnifier returns to the existing query");
    DestroyWindow(picker.win);
}

void testPickerCurrentSave(const fs::path& sample) {
    const auto root=fs::temp_directory_path()/(L"suzerain-picker-"+writeId());
    const auto newest=root/L"Slot.json", other=root/L"Other.json", current=root/L"older"/L"Slot.json";
    fs::create_directories(current.parent_path());
    fs::copy_file(sample,newest);fs::copy_file(sample,other);fs::copy_file(sample,current);
    const auto now=fs::file_time_type::clock::now();
    fs::last_write_time(newest,now);
    fs::last_write_time(other,now-std::chrono::hours(1));
    fs::last_write_time(current,now-std::chrono::hours(2));
    const auto contents=readFile(sample);
    auto openPicker=[&](const fs::path& opened,const fs::path& expected,bool refresh=false){
        loadDocumentBytes(contents,opened,opened.empty()?demo::sordland:0);
        save_picker::State picker;
        picker.roots={root};
        beginPickerScan(picker);finishPickerScan(picker);
        check(picker.rows.size()==3 && fs::path(textOf(picker.path))==expected,
              "Reopening selects the current full path, or the newest save if it is absent");
        if(refresh){
            ListView_SetItemState(picker.list,1,LVIS_SELECTED|LVIS_FOCUSED,LVIS_SELECTED|LVIS_FOCUSED);
            SendMessageW(picker.win,WM_COMMAND,save_picker::RESCAN,0);
            finishPickerScan(picker);
            check(fs::path(textOf(picker.path))==other,"Refreshing preserves the player's new selection");
        }
        DestroyWindow(picker.win);
    };
    const auto alternate=current.parent_path()/L"."/L"SLOT.JSON";
    openPicker(fs::exists(alternate)?alternate:current,current,true);
    openPicker(root/L"missing"/L"Slot.json",newest);
    openPicker({},newest);
    for(const auto& path:{current,other,newest,current.parent_path(),root})fs::remove(path);
}

void testPickerFilterSelection(const fs::path& mainSample,const fs::path& riziaSample){
    const auto root=fs::temp_directory_path()/(L"suzerain-filter-selection-"+writeId());
    const auto newest=root/L"Slot.json",older=root/L"older"/L"Slot.json",palace=root/L"Palace.json";
    const auto lens=root/L"Show.json";
    fs::create_directories(older.parent_path());
    std::ofstream(lens,std::ios::binary)<<demo::bytes(demo::neutralLens);
    fs::copy_file(mainSample,newest);fs::copy_file(mainSample,older);fs::copy_file(riziaSample,palace);
    const auto now=fs::file_time_type::clock::now();
    fs::last_write_time(newest,now);fs::last_write_time(palace,now-std::chrono::hours(1));
    fs::last_write_time(older,now-std::chrono::hours(2));
    fs::last_write_time(lens,now-std::chrono::hours(3));
    loadDocumentBytes(readFile(mainSample),older,0);
    save_picker::State picker;picker.roots={root};
    beginPickerScan(picker);finishPickerScan(picker);
    auto shows=[&](const fs::path& expected){
        return IsWindowEnabled(picker.open) && fs::path(textOf(picker.path))==expected;
    };
    auto campaign=[&](int value){
        SendMessageW(picker.campaign,CB_SETCURSEL,value,0);
        SendMessageW(picker.win,WM_COMMAND,MAKEWPARAM(save_picker::CAMPAIGN_FILTER,CBN_SELCHANGE),
                     reinterpret_cast<LPARAM>(picker.campaign));
    };
    check(shows(older),"Initial selection uses the full path of the open save");
    auto sortBy=[&](int column){
        NMLISTVIEW event{};event.hdr={picker.list,save_picker::LIST,LVN_COLUMNCLICK};event.iSubItem=column;
        SendMessageW(picker.win,WM_NOTIFY,save_picker::LIST,reinterpret_cast<LPARAM>(&event));
    };
    auto firstPath=[&](){return picker.result.saves.at(picker.rows.at(0)).path;};
    sortBy(0);
    check(firstPath()==palace && shows(older),"Sorting by filename keeps the path of the selected duplicate");
    sortBy(0);
    check(firstPath()==newest && shows(older),"Filename ties keep newest-first order");
    sortBy(3);
    check(picker.descending && firstPath()==newest && shows(older),"Turn sort starts with the highest turn");
    sortBy(3);
    check(!picker.descending && firstPath()==lens && shows(older),"A second click reverses turn order");
    sortBy(1);
    check(picker.sortColumn==1 && shows(older),"Campaign sorting preserves the selected path");
    sortBy(4);
    check(picker.descending && firstPath()==newest && shows(older),"Modified time restores the discovery order");
    sortBy(4);
    check(!picker.descending && firstPath()==lens && shows(older),"Oldest-first order uses timestamps rather than localized labels");
    sortBy(4);
    NMITEMACTIVATE blank{};blank.hdr={picker.list,save_picker::LIST,NM_DBLCLK};blank.iItem=-1;
    SendMessageW(picker.win,WM_NOTIFY,save_picker::LIST,reinterpret_cast<LPARAM>(&blank));
    MSG posted{};
    check(!PeekMessageW(&posted,picker.win,WM_COMMAND,WM_COMMAND,PM_NOREMOVE),
          "Double-clicking empty list space cannot open the selected save");
    campaign(3);
    check(picker.rows.size()==1 && shows(lens),"Neutral Lens filter selects its campaign");
    SetWindowTextW(picker.filter,L"中立镜头");
    check(shows(lens),"Neutral Lens can be found by its Chinese name");
    SetWindowTextW(picker.filter,L"Rizia");
    check(picker.rows.empty(),"Neutral Lens does not inherit the Rizia search aliases");
    SetWindowTextW(picker.filter,L"");
    campaign(0);
    SetWindowTextW(picker.filter,L"Palace");
    check(shows(palace),"A matching fallback is available while the preferred save is hidden");
    SetWindowTextW(picker.filter,L"no such save");
    check(!IsWindowEnabled(picker.open) && textOf(picker.path).empty(),"Zero results clear the path and disable Open");
    SendMessageW(picker.win,WM_COMMAND,IDOK,0);
    check(picker.choice.empty(),"Accept with zero results cannot open the hidden preferred file");
    SendMessageW(picker.clearSearch,BM_CLICK,0,0);
    check(shows(older),"Clearing the query restores the older save despite an identically named newer file");
    campaign(2);
    check(shows(palace),"Changing campaigns selects a visible match");
    SendMessageW(picker.win,WM_COMMAND,save_picker::RESCAN,0);
    finishPickerScan(picker);
    check(shows(palace),"A rescan keeps a matching save available in the filtered campaign");
    campaign(0);
    check(shows(older),"Clearing the campaign after a rescan restores the preferred path");
    SetWindowTextW(picker.filter,L"Slot");
    SetFocus(picker.list);SendMessageW(picker.list,WM_KEYDOWN,VK_UP,1);
    check(shows(newest),"Keyboard navigation selects the other save with the same filename");
    SetWindowTextW(picker.filter,L"Palace");
    SetWindowTextW(picker.filter,L"");
    check(shows(newest),"Broadening a query restores the last keyboard selection");
    campaign(2);
    RECT bounds{};ListView_GetSubItemRect(picker.list,0,1,LVIR_BOUNDS,&bounds);
    NMITEMACTIVATE click{};click.hdr={picker.list,save_picker::LIST,NM_CLICK};click.iItem=-1;
    click.ptAction={(bounds.left+bounds.right)/2,(bounds.top+bounds.bottom)/2};
    SendMessageW(picker.win,WM_NOTIFY,save_picker::LIST,reinterpret_cast<LPARAM>(&click));
    campaign(0);
    check(shows(palace),"Clicking an already highlighted result in another column makes it the preferred save");
    SetWindowTextW(picker.filter,L"Slot");
    check(shows(newest),"A temporary fallback still receives the visible selection");
    SendMessageW(picker.win,WM_COMMAND,IDOK,0);
    check(picker.choice==newest,"Accept opens the visible match while the preferred save is filtered out");
    DestroyWindow(picker.win);
    loadDocumentBytes(readFile(mainSample),{},demo::sordland);
    save_picker::State fresh;fresh.roots={root};
    beginPickerScan(fresh);
    SetWindowTextW(fresh.filter,L"no initial results");
    finishPickerScan(fresh);
    check(fresh.rows.empty() && !IsWindowEnabled(fresh.open),"A new picker can start without matches");
    SetWindowTextW(fresh.filter,L"");
    check(fs::path(textOf(fresh.path))==newest,"The first available save is initially selected");
    fs::last_write_time(palace,now+std::chrono::hours(1));
    SendMessageW(fresh.win,WM_COMMAND,save_picker::RESCAN,0);finishPickerScan(fresh);
    check(fs::path(textOf(fresh.path))==newest,"A newer timestamp on refresh does not move the initial selection");
    DestroyWindow(fresh.win);
    for(const auto& path:{newest,older,palace,lens,older.parent_path(),root})fs::remove(path);
}

void testSearchControls(const fs::path& sample) {
    loadDocument(sample,false);
    navigate(4);
    auto shown=[](HWND control){return (GetWindowLongPtrW(control,GWL_STYLE)&WS_VISIBLE)!=0;};
    auto clear=ctl(CLEAR_FIELD_SEARCH);
    check(!shown(clear),"An empty search leaves the full input usable");
    SetFocus(g.grid);
    const auto area=workspaceGeometry();
    SendMessageW(g.win,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(px(area.left+12),px(area.toolsY+16)));
    check(GetFocus()==g.search && textOf(g.search).empty(),"Clicking the field magnifier focuses the search edit");
    const auto allFields=g.rows.size();
    SetWindowTextW(g.search,L"GovernmentBudget");
    check(shown(clear) && !g.rows.empty() && g.rows.size()<allFields,"Typing exposes the clear action and filters the grid");
    RECT input{},button{};
    GetWindowRect(g.search,&input);GetWindowRect(clear,&button);
    check(input.right<=button.left && button.right-button.left>=px(24),"Clear button has a separate pointer target");
    SendMessageW(clear,BM_CLICK,0,0);
    MSG click{};
    check(PeekMessageW(&click,g.win,WM_APP+1,WM_APP+1,PM_REMOVE)!=0,"Native clear button posts its action");
    DispatchMessageW(&click);
    check(!shown(clear) && textOf(g.search).empty() && g.rows.size()==allFields,"Clear button resets the query and restores all fields");
    SetWindowTextW(g.search,L"PersonalWealth");
    MSG key{};key.hwnd=g.search;key.message=WM_KEYDOWN;key.wParam=VK_ESCAPE;
    check((SendMessageW(g.search,WM_GETDLGCODE,key.wParam,(LPARAM)&key)&DLGC_WANTMESSAGE)!=0,"A filled search handles Escape before dialog navigation");
    SendMessageW(g.search,WM_KEYDOWN,VK_ESCAPE,0);
    check(!shown(clear) && textOf(g.search).empty(),"Escape clears a search without leaving the editor");
    navigate(0);
}

void dialogTab(bool backwards){
    BYTE previous[256]{},state[256]{};
    check(GetKeyboardState(previous)!=0,"Read the test thread's keyboard state");
    std::copy_n(previous,256,state);
    state[VK_SHIFT]=backwards?0x80:0;
    check(SetKeyboardState(state)!=0,"Set the test thread's Tab direction");
    MSG key{};
    key.hwnd=GetFocus();key.message=WM_KEYDOWN;key.wParam=VK_TAB;key.lParam=1;
    const bool consumed=IsDialogMessageW(g.win,&key)!=0;
    SetKeyboardState(previous);
    check(consumed,"The editor's dialog loop handles Tab");
}

void testGuideKeyboard() {
    navigate(7);
    for(int page:{HELP_USAGE,HELP_LICENSES}){
        command(page,BN_CLICKED);
        SetFocus(ctl(HELP_LICENSES));
        dialogTab(false);
        check(GetFocus()==g.helpText && SendMessageW(g.helpText,EM_GETSEL,0,0)==0,
              "Tab reaches the document at the beginning without selecting all text");
        const auto content=textOf(g.helpText);
        check(!content.empty(),"The selected guide or license is present");
        SendMessageW(g.helpText,WM_CHAR,'x',1);
        check(textOf(g.helpText)==content,"The document stays read-only during keyboard navigation");
        if(page==HELP_LICENSES){
            SendMessageW(g.helpText,WM_KEYDOWN,VK_NEXT,1);
            check(SendMessageW(g.helpText,EM_GETFIRSTVISIBLELINE,0,0)>0,"Page Down scrolls the license text");
            SendMessageW(g.helpText,WM_KEYDOWN,VK_PRIOR,1);
            check(SendMessageW(g.helpText,EM_GETFIRSTVISIBLELINE,0,0)==0,"Page Up returns to the first license line");
        }
        dialogTab(false);
        check(GetFocus()!=nullptr && GetFocus()!=g.helpText,"Tab exits the document");
        dialogTab(true);
        check(GetFocus()==g.helpText,"Shift+Tab returns to the document");
        dialogTab(true);
        check(GetFocus()==ctl(HELP_LICENSES),"Shift+Tab exits the document to its page controls");
    }
    command(HELP_USAGE,BN_CLICKED);
    navigate(0);
}

void testFieldDetailKeyboard(const fs::path& sample) {
    const auto original=readFile(sample);
    loadDocumentBytes(original,sample,0);
    for(int page:{0,4}){
        navigate(page);
        const std::string field="BaseGame.GovernmentBudget";
        selectRow(field);
        const auto detail=textOf(g.desc);
        check(detail.size()>=5,"The selected field has a description to read");
        SetFocus(g.grid);
        dialogTab(false);
        check(GetFocus()==g.desc && SendMessageW(g.desc,EM_GETSEL,0,0)==0,
              "Tab reaches the description without automatically selecting it");
        SendMessageW(g.desc,EM_SETSEL,1,5);
        if(page==4 && hostedClipboardAvailable()){
            SendMessageW(g.desc,WM_COPY,0,0);
            check(OpenClipboard(g.win)!=0,"Open the hosted Windows clipboard after copying field details");
            auto data=GetClipboardData(CF_UNICODETEXT);
            auto copied=data?static_cast<const wchar_t*>(GlobalLock(data)):nullptr;
            const bool correct=copied && detail.substr(1,4)==copied;
            if(copied)GlobalUnlock(data);
            CloseClipboard();
            check(correct,"Native copying includes just the selected portion of the description");
        }
        dialogTab(false);
        check(GetFocus()==ctl(FIELD_FAVORITE),"Tab leaves the description for the favorite button");
        dialogTab(true);
        check(GetFocus()==g.desc && SendMessageW(g.desc,EM_GETSEL,0,0)==MAKELONG(1,5),
              "Shift+Tab returns to the existing text selection");
        SendMessageW(g.desc,WM_CHAR,'x',1);
        dialogTab(true);
        check(GetFocus()==g.grid && textOf(g.desc)==detail && g.selected==field && pending().empty(),
              "Returning to the list preserves the read-only text, selected field and clean preview");
    }
    check(readFile(sample)==original,"Navigating descriptions leaves the sample file intact");
}

void testFieldActivation(const fs::path& sample) {
    const auto original=readFile(sample);
    const auto modified=fs::last_write_time(sample);
    loadDocumentBytes(original,sample,0);
    navigate(4);
    const std::string budget="BaseGame.GovernmentBudget";
    selectRow(budget);
    MSG enter{};
    enter.hwnd=g.grid;enter.message=WM_KEYDOWN;enter.wParam=VK_RETURN;
    check((SendMessageW(g.grid,WM_GETDLGCODE,VK_RETURN,reinterpret_cast<LPARAM>(&enter)) & DLGC_WANTMESSAGE)!=0,
          "The focused field list receives Enter from the dialog message loop");
    auto activate=[&](UINT code,int row=-1){
        NMITEMACTIVATE item{};
        item.hdr={g.grid,GRID,code};
        item.iItem=row;
        SetFocus(g.grid);
        SendMessageW(g.win,WM_NOTIFY,GRID,reinterpret_cast<LPARAM>(&item));
    };
    const int budgetRow=ListView_GetNextItem(g.grid,-1,LVNI_SELECTED);
    for(UINT code:{NM_RETURN,NM_DBLCLK}){
        SendMessageW(g.edit,EM_SETSEL,1,1);
        activate(code,budgetRow);
        check(GetFocus()==g.edit && SendMessageW(g.edit,EM_GETSEL,0,0)==MAKELONG(0,2) &&
              textOf(g.edit)==L"10" && pending().empty() && !g.editingDirty,
              "Activating a numeric field selects its full value without staging an edit");
    }
    activate(NM_DBLCLK,-1);
    check(GetFocus()==g.grid,"Double-clicking blank list space keeps focus in the list");

    const std::string flag="BaseGame.Faction_OldGuard_Content";
    selectRow(flag);
    activate(NM_RETURN);
    check(GetFocus()==ctl(BOOL_FALSE) && !g.editingDirty && pending().empty(),
          "Enter focuses the current false value without toggling it");
    command(BOOL_TRUE,BN_CLICKED);
    activate(NM_RETURN);
    check(GetFocus()==ctl(BOOL_TRUE) && g.editingDirty && pending().empty(),
          "Enter focuses a draft true value without applying it");
    check(applyInput(),"Stage the boolean for the review test");
    const rizia::ChangeMap edits{{flag,"true"}};
    SetWindowTextW(g.search,L"NoSuchSyntheticField");
    activate(NM_RETURN);
    check(GetFocus()!=g.edit && g.rows.empty() && pending()==edits,"An empty result cannot activate a field");
    navigate(5);
    selectRow(flag);
    activate(NM_RETURN);
    check(GetFocus()==g.grid && pending()==edits && !g.editingDirty,"Enter in review preserves the pending change");
    check(readFile(sample)==original && fs::last_write_time(sample)==modified,
          "Field and review activation preserve the source file and its timestamp");
}

void testHistoryShortcuts(const fs::path& sample) {
    const auto bytes=readFile(sample);
    loadDocumentBytes(bytes,sample,0);
    navigate(0);
    const std::string budget="BaseGame.GovernmentBudget";
    const rizia::ChangeMap changed{{budget,"41"}};
    SetWindowTextW(g.search,L"GB");
    selectRow(budget);
    SetWindowTextW(g.edit,L"41");
    check(applyInput() && pending()==changed,"Stage a budget edit before testing history shortcuts");
    check(handleEditorShortcut('Z',g.grid) && pending().empty() && g.session->canRedo(),
          "Ctrl+Z in the grid undoes a save edit");

    SendMessageW(g.search,EM_SETSEL,1,2);
    for(auto key:{'Y','Z'})
        check(!handleEditorShortcut(key,g.search),"The search box handles its own text history shortcuts");
    check(pending().empty() && g.session->canRedo() && g.selected==budget &&
          textOf(g.search)==L"GB" && SendMessageW(g.search,EM_GETSEL,0,0)==MAKELONG(1,2),
          "Search shortcuts leave the query, selection, caret and save history intact");

    SendMessageW(g.edit,EM_SETSEL,1,1);
    check(!handleEditorShortcut('Y',g.edit) && pending().empty() && g.session->canRedo(),
          "The value box cannot reapply an undone save edit");
    SetWindowTextW(g.edit,L"-7");
    SendMessageW(g.edit,EM_SETSEL,0,2);
    for(auto key:{'Z','Y'})
        check(!handleEditorShortcut(key,g.edit),"An uncommitted value keeps its text history shortcuts");
    check(g.editingDirty && textOf(g.edit)==L"-7" && SendMessageW(g.edit,EM_GETSEL,0,0)==MAKELONG(0,2) &&
          g.selected==budget && pending().empty() && g.session->canRedo(),
          "Shortcut dispatch preserves the value draft, selection and available save redo");

    command(UNDOONE,0);
    for(int repeat=0;repeat<2;++repeat) {
        check(handleEditorShortcut('Y',g.grid) && pending()==changed && !g.session->canRedo(),
              "Ctrl+Y in the grid reapplies the staged budget");
        check(handleEditorShortcut('Z',g.grid) && pending().empty() && g.session->canRedo(),
              "The redone budget remains undoable in the grid");
    }
    check(g.doc->render({})==bytes && readFile(sample)==bytes,"History shortcuts preserve the synthetic source");
}

void CALLBACK dismissValidationWarning(HWND,UINT,UINT_PTR,DWORD);
void testDraftMatchesEffectiveValue(const fs::path& sample){
    const auto bytes=readFile(sample);
    const auto stamp=fs::last_write_time(sample);
    loadDocumentBytes(bytes,sample,0);
    navigate(4);
    const std::string budget="BaseGame.GovernmentBudget",flag="BaseGame.Faction_OldGuard_Content";
    selectRow(budget);
    auto replaceText=[](const wchar_t* value){
        SendMessageW(g.edit,EM_SETSEL,0,-1);
        SendMessageW(g.edit,EM_REPLACESEL,TRUE,reinterpret_cast<LPARAM>(value));
    };
    replaceText(L"17");
    check(g.editingDirty && IsWindowEnabled(ctl(HISTORY_UNDO)) && textOf(g.win).front()==L'*',
          "An unapplied numeric change marks the editor dirty");
    check(SendMessageW(g.edit,EM_CANUNDO,0,0) && SendMessageW(g.edit,EM_UNDO,0,0) &&
          textOf(g.edit)==L"10" && !g.editingDirty && !IsWindowEnabled(ctl(HISTORY_UNDO)) &&
          textOf(g.win)==APP_TITLE && discardIfNeeded(),"Native text undo restores the clean document");
    command(APPLY,BN_CLICKED);
    check(g.noticeText==L"没有需要保存的修改" && !g.session->canUndo(),"Applying the saved value creates no history or pending notice");
    replaceText(L"17");
    command(APPLY,BN_CLICKED);
    check(pending().at(budget)=="17" && !g.editingDirty,"Applying a different value stages it");
    SetWindowTextW(g.edit,L"10");
    check(g.editingDirty,"The saved value differs from an already staged value");
    SetWindowTextW(g.edit,L"17");
    check(!g.editingDirty && pending().at(budget)=="17" && textOf(g.win).front()==L'*',
          "Restoring the staged value leaves only the genuine pending change");
    command(HISTORY_UNDO,0);
    check(pending().empty() && IsWindowEnabled(ctl(HISTORY_REDO)),"Undo restores the saved value and offers redo");
    for(const auto* value:{L"",L"not a number",L"41"}){
        replaceText(value);
        check(g.editingDirty && !IsWindowEnabled(ctl(HISTORY_REDO)) && g.session->canRedo(),
              "Incomplete, invalid and valid drafts protect their input and preserve the redo history");
        SendMessageW(g.edit,EM_UNDO,0,0);
        check(!g.editingDirty && textOf(g.edit)==L"10" && IsWindowEnabled(ctl(HISTORY_REDO)),
              "Native text undo exposes the same save redo when the draft disappears");
    }
    selectRow("BaseGame.PersonalWealth");
    for(const auto* value:{L"0009223372036854775808",L"0005x"}){
        SetWindowTextW(g.edit,value);
        const auto timer=SetTimer(nullptr,0,30,dismissValidationWarning);
        check(timer!=0,"Schedule dismissal of the invalid resource warning");
        const bool applied=applyInput();
        KillTimer(nullptr,timer);
        check(!applied && g.editingDirty && textOf(g.edit)==value && pending().empty() && g.session->canRedo(),
              "An overflowing or malformed padded resource remains invalid and preserves the draft and redo");
    }
    SetWindowTextW(g.edit,L" 0005 ");
    check(!g.editingDirty && IsWindowEnabled(ctl(HISTORY_REDO)),"Resource spelling that applies to the same integer leaves redo available");
    selectRow(flag);
    for(int id:{BOOL_FALSE,BOOL_TRUE,BOOL_FALSE}){
        command(id,BN_CLICKED);
        check(g.editingDirty==(id==BOOL_TRUE) && bool(IsWindowEnabled(ctl(HISTORY_REDO)))==(id==BOOL_FALSE),
              "Only the other boolean value creates a draft");
    }
    command(HISTORY_REDO,0);
    check(pending().at(budget)=="17" && readFile(sample)==bytes && fs::last_write_time(sample)==stamp,
          "Redo replays the original edit without writing the source");
    navigate(0);
}

void testPendingFilterOnRowChange(const fs::path& sample){
    const auto bytes=readFile(sample);
    const auto stamp=fs::last_write_time(sample);
    const std::string budget="BaseGame.GovernmentBudget",wealth="BaseGame.PersonalWealth";
    const rizia::ChangeMap pair={{budget,"15"},{wealth,"10"}};
    auto start=[&]{
        loadDocumentBytes(bytes,sample,0);
        navigate(0);
        g.session->applyBatch(pair);
        command(FILTER_CHANGED,BN_CLICKED);
        selectRow(budget);
    };
    auto settle=[]{
        MSG msg{};
        while(PeekMessageW(&msg,g.win,reconcilePendingRowsMessage,reconcilePendingRowsMessage,PM_REMOVE))
            DispatchMessageW(&msg);
    };
    start();
    SetWindowTextW(g.edit,L"10");
    SetFocus(g.grid);SendMessageW(g.grid,WM_KEYDOWN,VK_DOWN,1);
    check(g.selected==wealth && !pending().count(budget),"The Down key stages the restored value and reaches the next field");
    settle();
    check(g.rows==std::vector<std::string>{wealth} && g.selected==wealth && textOf(g.edit)==L"10" &&
          ListView_GetNextItem(g.grid,-1,LVNI_SELECTED)==0 && GetFocus()==g.grid,
          "The pending filter removes the old row and keeps the destination selected and focused");
    command(HISTORY_UNDO,0);
    check(g.rows.size()==2 && pending()==pair,"Undo makes the restored field visible again");
    command(HISTORY_REDO,0);
    check(g.rows==std::vector<std::string>{wealth},"Redo removes the restored row again");
    SetWindowTextW(g.edit,L"5");
    ListView_SetItemState(g.grid,0,0,LVIS_SELECTED);
    settle();
    check(g.rows.empty() && !ListView_GetItemCount(g.grid) && g.selected.empty() &&
          !IsWindowEnabled(g.edit) && g.previewCount==0,"Leaving the last restored row shows an empty filtered list");

    start();
    SetWindowTextW(g.edit,L"invalid");
    const auto timer=SetTimer(nullptr,0,30,dismissValidationWarning);
    check(timer!=0,"Schedule dismissal of the invalid draft warning");
    SendMessageW(g.grid,WM_KEYDOWN,VK_DOWN,1);
    MSG warning{};
    check(PeekMessageW(&warning,g.win,gridValidationMessage,gridValidationMessage,PM_REMOVE),
          "A rejected row change queues its warning outside the native selection callback");
    DispatchMessageW(&warning);
    KillTimer(nullptr,timer);settle();
    check(!PeekMessageW(&warning,g.win,gridValidationMessage,gridValidationMessage,PM_NOREMOVE) &&
          g.rows.size()==2 && g.editingDirty && g.selected==budget && pending()==pair &&
          GetFocus()==g.edit && textOf(g.edit)==L"invalid","One warning preserves the input and both pending rows");
    SetWindowTextW(g.edit,L"10");
    selectRow(wealth);
    SetWindowTextW(g.edit,L"28");SetFocus(g.edit);SendMessageW(g.edit,EM_SETSEL,1,2);
    settle();
    check(g.rows==std::vector<std::string>{wealth} && g.editingDirty && textOf(g.edit)==L"28" &&
          GetFocus()==g.edit && SendMessageW(g.edit,EM_GETSEL,0,0)==MAKELONG(1,2),
          "Pruning a previous row preserves a new draft and its text selection");

    start();
    SetWindowTextW(g.edit,L"10");selectRow(wealth);
    navigate(5);settle();
    check(g.rows==std::vector<std::string>{wealth} && g.tab==5 && g.review.size()==1,
          "A queued filter update leaves a newer review page intact");
    start();
    SetWindowTextW(g.edit,L"10");selectRow(wealth);
    loadDocumentBytes(bytes,sample,0);settle();
    check(!g.changedOnly && g.rows.size()>2 && g.selected==budget && pending().empty() &&
          readFile(sample)==bytes && fs::last_write_time(sample)==stamp,
          "A queued filter update after reopening keeps the new document and full list intact");
    start();
    SetWindowTextW(g.edit,L"invalid");SendMessageW(g.grid,WM_KEYDOWN,VK_DOWN,1);
    SetWindowTextW(g.edit,L"15");
    check(g.gridValidationError.empty() && !g.editingDirty,"Correcting the field cancels a queued warning");
    loadDocumentBytes(bytes,sample,0);
    check(PeekMessageW(&warning,g.win,gridValidationMessage,gridValidationMessage,PM_REMOVE),
          "The obsolete warning message can arrive after replacing the document");
    DispatchMessageW(&warning);
    check(!g.editingDirty && g.rows.size()>2 && pending().empty(),"Late validation does not affect the reopened save");
}

void testInspectorLayout(const fs::path& sample){
    loadDocument(sample,false);
    navigate(4);
    auto bounds=[](HWND child){
        RECT r{};GetWindowRect(child,&r);
        MapWindowPoints(nullptr,g.win,reinterpret_cast<POINT*>(&r),2);
        return r;
    };
    auto settle=[](){
        MSG msg{};int dispatched=0;
        while(dispatched<16 && PeekMessageW(&msg,g.desc,WM_APP,0xBFFF,PM_REMOVE)){
            DispatchMessageW(&msg);++dispatched;
        }
        check(dispatched<16,"Inspector text wrapping settles after resize");
    };
    SetWindowPos(g.win,nullptr,0,0,px(1160),px(770),SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE);
    SetWindowTextW(g.desc,L"One line of context.");
    settle();
    RECT shortNote=bounds(g.desc);
    check(shortNote.bottom-shortNote.top<px(60) && (GetWindowLongPtrW(g.desc,GWL_STYLE)&WS_VSCROLL)==0,
          "Brief field descriptions use a compact inspector");
    SetWindowPos(g.win,nullptr,0,0,px(680),px(485),SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE);
    std::wstring longNote;
    for(int i=0;i<40;++i)longNote+=L"Field context and the raw variable name.\r\n";
    SetWindowTextW(g.desc,longNote.c_str());
    settle();
    const auto area=workspaceGeometry();
    const RECT longBounds=bounds(g.desc),apply=bounds(ctl(APPLY)),search=bounds(g.search);
    check(longBounds.bottom<=px(area.bottom) && longBounds.bottom-longBounds.top>=px(12) &&
          (GetWindowLongPtrW(g.desc,GWL_STYLE)&WS_VSCROLL)!=0,"Long notes scroll above the compact footer");
    check(search.right>search.left && apply.bottom<=longBounds.top && apply.right<=px(area.width),
          "Compact search and inspector actions remain visible above long notes");
    SetWindowTextW(g.desc,L"Short.");
    settle();
    check((GetWindowLongPtrW(g.desc,GWL_STYLE)&WS_VSCROLL)==0 &&
          bounds(g.desc).bottom< longBounds.bottom,"Shortening a description releases the scroll area");
    int previousLanguage=i18n::language;
    for(int language=0;language<11;++language) {
        i18n::setLanguage(language);fonts();layout();
        auto dc=GetDC(g.win);auto old=SelectObject(dc,g.font);
        for(const auto& item: {std::pair<int,const wchar_t*>{FILTER_CHANGED,L"只看待保存"},
                                {FILTER_FAVORITES,L"只看收藏"},{PATCH_IMPORT,L"导入方案"}}) {
            auto caption=tr(item.second);SIZE size{};
            GetTextExtentPoint32W(dc,caption.c_str(),static_cast<int>(caption.size()),&size);
            RECT button=bounds(ctl(item.first));
            check(button.right-button.left>=size.cx+px(item.first==FILTER_CHANGED?25:6) &&
                  button.top>=bounds(g.search).bottom && button.bottom<=bounds(g.grid).top,
                  "Compact advanced filter fits its localized label below the search field");
        }
        SelectObject(dc,old);ReleaseDC(g.win,dc);
    }
    i18n::setLanguage(previousLanguage);fonts();layout();
}

void CALLBACK dismissValidationWarning(HWND,UINT,UINT_PTR,DWORD){
    EnumThreadWindows(GetCurrentThreadId(),[](HWND popup,LPARAM)->BOOL{
        wchar_t kind[16]{};
        GetClassNameW(popup,kind,16);
        if(std::wstring(kind)==L"#32770")EndDialog(popup,IDOK);
        return TRUE;
    },0);
}

// Keep the application code on its normal registry path while isolating every test run.
class AppearanceTestRegistry {
    std::wstring path_ = L"Software\\SuzerainSaveStudio-Tests-" + writeId();
    HKEY root_ = nullptr;
public:
    AppearanceTestRegistry(){
        if(RegCreateKeyExW(HKEY_CURRENT_USER,path_.c_str(),0,nullptr,REG_OPTION_NON_VOLATILE,
                           KEY_ALL_ACCESS,nullptr,&root_,nullptr)!=ERROR_SUCCESS)
            throw std::runtime_error("Create temporary appearance test key");
        if(RegOverridePredefKey(HKEY_CURRENT_USER,root_)!=ERROR_SUCCESS){
            RegCloseKey(root_);
            RegDeleteKeyW(HKEY_CURRENT_USER,path_.c_str());
            throw std::runtime_error("Isolate appearance preferences");
        }
    }
    ~AppearanceTestRegistry(){
        RegOverridePredefKey(HKEY_CURRENT_USER,nullptr);
        RegCloseKey(root_);
        RegDeleteTreeW(HKEY_CURRENT_USER,path_.c_str());
    }
    AppearanceTestRegistry(const AppearanceTestRegistry&)=delete;
    AppearanceTestRegistry& operator=(const AppearanceTestRegistry&)=delete;
};

double textContrast(COLORREF ink, COLORREF surface){
    auto linear = [](BYTE channel){
        const double value = channel / 255.0;
        return value <= 0.04045 ? value / 12.92 : std::pow((value + 0.055) / 1.055, 2.4);
    };
    auto luminance = [&](COLORREF color){
        return 0.2126 * linear(GetRValue(color)) + 0.7152 * linear(GetGValue(color)) +
               0.0722 * linear(GetBValue(color));
    };
    const double a = luminance(ink), b = luminance(surface);
    return (std::max(a,b) + 0.05) / (std::min(a,b) + 0.05);
}

void testBackupRefreshAndRestore(const fs::path& sample){
    AppearanceTestRegistry registry;
    const auto root=fs::temp_directory_path()/(L"suzerain-backup-ui-"+writeId());
    const auto target=root/L"Active.json",folder=root/L".rizia-backups";
    fs::create_directories(folder);
    fs::copy_file(sample,target);
    const auto original=readFile(target);
    loadDocumentBytes(original,target,0);
    navigate(6);
    const int count=std::max(1,ListView_GetCountPerPage(g.grid))+5;
    const auto backupBytes=original+"\n";
    for(int i=0;i<count;++i)
        std::ofstream(folder/(L"Active.json.slot-"+std::to_wstring(i)+L".bak"),std::ios::binary)<<backupBytes;
    command(BACKUP_REFRESH,0);
    check(static_cast<int>(g.backups.size())==count,"Backup history extends beyond one page");
    const int last=count-1;
    ListView_SetItemState(g.grid,last,LVIS_SELECTED|LVIS_FOCUSED,LVIS_SELECTED|LVIS_FOCUSED);
    ListView_EnsureVisible(g.grid,last,FALSE);
    const auto selected=g.backups[last].path;
    command(BACKUP_REFRESH,0);
    const int top=ListView_GetTopIndex(g.grid);
    check(g.backupIndex==last && g.backups[last].path==selected &&
          ListView_GetNextItem(g.grid,-1,LVNI_SELECTED)==last &&
          top<=last && last<top+ListView_GetCountPerPage(g.grid),
          "Refreshing keeps the previewed backup selected and in view");

    auto cancelShown=[]{return (GetWindowLongPtrW(ctl(BACKUP_CANCEL),GWL_STYLE)&WS_VISIBLE)!=0;};
    command(BACKUP_RESTORE,0);
    check(g.restoreArmed && cancelShown(),"The first restore click shows its cancel action");
    SetFocus(ctl(BACKUP_CANCEL));
    command(BACKUP_CANCEL,BN_CLICKED);
    check(!g.restoreArmed && !cancelShown() && GetFocus()==g.grid && g.backupIndex==last &&
          ListView_GetNextItem(g.grid,-1,LVNI_SELECTED)==last && readFile(target)==original && readFile(selected)==backupBytes,
          "Cancelling returns to the same backup without writing either file");
    SendMessageW(g.grid,WM_KEYDOWN,VK_UP,1);
    check(g.backupIndex==last-1 && !g.restoreArmed,"An arrow previews the adjacent backup after cancellation");
    SendMessageW(g.grid,WM_KEYDOWN,VK_DOWN,1);
    check(g.backupIndex==last,"The original backup remains reachable by keyboard");
    command(BACKUP_RESTORE,0);
    SetFocus(ctl(BACKUP_REFRESH));
    command(BACKUP_CANCEL,BN_CLICKED);
    check(!g.restoreArmed && GetFocus()==ctl(BACKUP_REFRESH),"Cancellation preserves focus on another backup action");
    command(BACKUP_RESTORE,0);
    std::ofstream(selected,std::ios::binary|std::ios::app).put('\n');
    const auto timer=SetTimer(nullptr,0,50,dismissValidationWarning);
    check(timer!=0,"Install a timer to dismiss the changed-backup warning");
    command(BACKUP_RESTORE,0);
    KillTimer(nullptr,timer);
    check(!g.restoreArmed && !cancelShown() && readFile(target)==original,
          "A changed backup clears confirmation and leaves the open save intact");
    for(const auto& backup:g.backups)fs::remove(backup.path);
    fs::remove(target);fs::remove(folder);fs::remove(root);
}

void testBackupSaveAs(){
    const auto root=fs::temp_directory_path()/(L"suzerain-backup-copy-"+writeId());
    const auto archive=root/L".RIZIA-BACKUPS",nested=archive/L"older";
    fs::create_directories(nested);
    const auto backup=nested/(L"Chapter.2.json.20261127-010203-004."+writeId()+L".bak");
    const auto copy=root/L"Chapter.2.recovered.json";
    const std::string original=std::string("\xEF\xBB\xBF")+"{\r\n"+
        R"("currentStoryPack":"StoryPack_Rizia","variables":"Variable={['RiziaDLC.Resources_Budget']=5,['RiziaDLC.Rizia_HUDStat_Budget_Max']=20}")"+"\r\n}\r\n";
    std::ofstream(backup,std::ios::binary)<<original;
    loadDocument(backup,false);
    SendMessageW(g.win,WM_CHANGEUISTATE,MAKEWPARAM(UIS_SET,UISF_HIDEFOCUS),0);
    check(handleEditorShortcut('S',GetFocus()) && !(SendMessageW(ctl(SAVEAS),WM_QUERYUISTATE,0,0)&UISF_HIDEFOCUS),
          "Ctrl+S reveals keyboard focus when opening the backup preview after pointer input");
    check(g.file==backup && g.backupCopyTarget==copy,"Suggest a new JSON beside the outer backup directory using the original slot name");
    check(g.review.empty() && IsWindowEnabled(ctl(SAVEAS)) && !IsWindowEnabled(ctl(CONFIRM_SAVE)) &&
          !IsWindowEnabled(ctl(PATCH_EXPORT)),"A pristine backup permits Save As with no patch or overwrite action");
    check(GetFocus()==ctl(SAVEAS),"An empty backup preview focuses the available Save As action");
    check(textOf(g.desc)==tr(L"请将备份另存为独立的 .json 存档。"),"The preview directs backup readers to a separate JSON save");
    RECT saveAs{},overwrite{};
    GetWindowRect(ctl(SAVEAS),&saveAs);GetWindowRect(ctl(CONFIRM_SAVE),&overwrite);
    check(saveAs.bottom<=overwrite.top,"Save As occupies the primary position for an open backup");
    command(CONFIRM_SAVE,BN_CLICKED);
    check(!fs::exists(copy) && readFile(backup)==original,"The overwrite command cannot write through a protected source");
    atomicSave(copy,g.doc->render(preparedChanges()),nullptr);
    check(readFile(copy)==original && readFile(backup)==original,"An unchanged recovery copy retains the BOM, CRLFs and original bytes");
    const std::string budget="RiziaDLC.Resources_Budget", cap="RiziaDLC.Rizia_HUDStat_Budget_Max";
    g.session->applyBatch({{budget,"15"}});refresh();
    check(IsWindowEnabled(ctl(SAVEAS)) && !IsWindowEnabled(ctl(CONFIRM_SAVE)) && IsWindowEnabled(ctl(PATCH_EXPORT)),
          "An edited recovery point permits a copy or patch and still protects its source");
    g.session->applyBatch({{cap,"2"}});refresh();
    check(!g.reviewError.empty() && !IsWindowEnabled(ctl(SAVEAS)),"An invalid cap cannot be saved from a backup");
    loadDocument(copy,false);navigate(5);
    check(g.backupCopyTarget.empty() && !IsWindowEnabled(ctl(SAVEAS)),"Opening the recovered file restores normal save controls");
    check(GetFocus()==ctl(NAV_BASE+5),"An unchanged regular save retains normal empty-preview focus");
    check(suggestedBackupCopy(archive/L"run.json.before.war.bak")==root/L"run.recovered.json",
          "Manually labeled backups use the original save name");
    const auto moved=root/L"Chapter.03.BAK";
    fs::copy_file(backup,moved);
    const auto name=moved.wstring();
    const auto bytes=(name.size()+2)*sizeof(wchar_t);
    HGLOBAL drop=GlobalAlloc(GHND,sizeof(DROPFILES)+bytes);
    check(drop!=nullptr,"Allocate a real shell drop with space for the double terminator");
    auto* files=static_cast<DROPFILES*>(GlobalLock(drop));
    files->pFiles=sizeof(DROPFILES);files->fWide=TRUE;
    std::memcpy(reinterpret_cast<BYTE*>(files)+files->pFiles,name.data(),name.size()*sizeof(wchar_t));
    GlobalUnlock(drop);
    SendMessageW(g.win,WM_DROPFILES,reinterpret_cast<WPARAM>(drop),0);
    navigate(5);
    check(g.file==moved && g.backupCopyTarget==root/L"Chapter.03.recovered.json" &&
          IsWindowEnabled(ctl(SAVEAS)) && !IsWindowEnabled(ctl(CONFIRM_SAVE)) && GetFocus()==ctl(SAVEAS),
          "Dropping a moved uppercase backup retains the dotted name and permits immediate Save As");
    check(!validRecoveryDestination(moved,moved) && !validRecoveryDestination(root/L"other.bak",moved) &&
          validRecoveryDestination(copy,moved),"A recovery copy allows an independent existing JSON and refuses BAK destinations");
    const auto alias=root/L"backup-alias.json";
    std::error_code linkError;fs::create_hard_link(moved,alias,linkError);
    if(!linkError){
        check(!validRecoveryDestination(alias,moved),"A JSON hard link to the opened backup cannot be its recovery destination");
        fs::remove(alias);
    }
    const auto oldBackup=archive/(moved.filename().wstring()+L".20261127-010203-004.bak");
    fs::copy_file(moved,oldBackup);navigate(6);
    check(g.backupDoc && !IsWindowEnabled(ctl(BACKUP_RESTORE)),
          "An old snapshot for the moved BAK remains readable without enabling restore over the BAK");
    command(BACKUP_RESTORE,BN_CLICKED);
    check(!g.restoreArmed && readFile(moved)==original,"A protected backup cannot be armed for in-place restore");
    fs::remove(oldBackup);fs::remove(moved);
    fs::remove(backup);fs::remove(copy);fs::remove(nested);fs::remove(archive);fs::remove(root);
}

void testReloadView(){
    AppearanceTestRegistry registry;
    const auto root=fs::temp_directory_path()/(L"suzerain-reload-view-"+writeId());
    const auto target=root/L"Active.json",other=root/L"Other.json",folder=root/L".rizia-backups";
    fs::create_directories(folder);
    const std::string score="BaseGame.Public_Opinion";
    const std::string initial=R"({"currentStoryPack":"StoryPack_Main","variables":"Variable={['BaseGame.GovernmentBudget']=3,['BaseGame.Public_Opinion']=9,['BaseGame.OpinionOther']=2}"})";
    const std::string updated=R"({"currentStoryPack":"StoryPack_Main","variables":"Variable={['BaseGame.GovernmentBudget']=8,['BaseGame.Public_Opinion']=17,['BaseGame.OpinionOther']=4}"})";
    const std::string removed=R"({"currentStoryPack":"StoryPack_Main","variables":"Variable={['BaseGame.GovernmentBudget']=10,['BaseGame.OpinionOther']=7}"})";
    auto write=[&](const std::string& data){std::ofstream(target,std::ios::binary)<<data;};
    auto reloadWithAnswer=[&](int answer){
        // The timer supplies the player's choice to the real discard confirmation.
        const auto timer=SetTimer(g.win,answer,30,[](HWND,UINT,UINT_PTR button,DWORD){
            EnumThreadWindows(GetCurrentThreadId(),[](HWND dialog,LPARAM choice)->BOOL{
                if(GetDlgItem(dialog,IDYES)&&GetDlgItem(dialog,IDNO))EndDialog(dialog,choice);
                return TRUE;
            },button);
        });
        check(timer!=0,"Schedule the reload confirmation answer");
        command(RELOAD,0);KillTimer(g.win,timer);
    };
    write(initial);loadDocument(target,false);navigate(0);
    SetWindowTextW(g.search,L"GovernmentBudget");
    navigate(4);SetWindowTextW(g.search,L"Opinion");selectRow(score);
    command(FIELD_FAVORITE,0);command(FILTER_FAVORITES,0);
    SetWindowTextW(g.edit,L"25");
    write(updated);reloadWithAnswer(IDNO);
    check(g.editingDirty && textOf(g.edit)==L"25" && g.doc->original==initial,
          "Cancelling a reload preserves the draft and the old document");
    reloadWithAnswer(IDYES);
    check(g.tab==4 && textOf(g.search)==L"Opinion" && g.favoritesOnly &&
          g.rows==std::vector<std::string>{score} && g.selected==score && textOf(g.edit)==L"17",
          "Reload shows the new disk value at the selected field with the same query and favorites filter");
    check(!g.editingDirty && pending().empty() && !g.session->canUndo() && !g.session->canRedo(),
          "Confirming reload starts clean editing history");
    write("{");
    const auto warning=SetTimer(nullptr,0,30,dismissValidationWarning);
    check(warning!=0,"Schedule dismissal of the invalid save warning");
    command(RELOAD,0);KillTimer(nullptr,warning);
    check(g.doc->original==updated && g.selected==score && textOf(g.edit)==L"17" &&
          g.favoritesOnly && textOf(g.search)==L"Opinion",
          "An unreadable replacement preserves the loaded document and field view");
    write(updated);
    navigate(0);check(textOf(g.search)==L"GovernmentBudget" && textOf(g.edit)==L"8",
                      "Reload retains the other field pages' searches and reads their new values");
    navigate(4);SetWindowTextW(g.edit,L"31");command(FILTER_CHANGED,0);
    reloadWithAnswer(IDYES);
    check(g.changedOnly && g.rows.empty() && g.selected.empty() && textOf(g.edit).empty() && !IsWindowEnabled(g.edit),
          "Pending-only remains enabled and displays no stale values after discarding pending changes");
    command(FILTER_CHANGED,0);write(removed);command(RELOAD,0);
    check(g.favoritesOnly && textOf(g.search)==L"Opinion" && g.rows.empty() && textOf(g.edit).empty(),
          "A removed favorite leaves its search empty and clears the inspector");
    command(FILTER_FAVORITES,0);
    check(g.selected=="BaseGame.OpinionOther" && textOf(g.edit)==L"7","An available match becomes the selected field");
    SetWindowTextW(g.edit,L"19");navigate(5);reloadWithAnswer(IDYES);
    check(g.tab==5 && g.review.empty() && g.rows.empty() && !IsWindowEnabled(ctl(CONFIRM_SAVE)),
          "Reload stays on Review with a freshly empty change list");
    const auto older=folder/L"Active.json.20261001-010203-001.bak";
    const auto newer=folder/L"Active.json.20261001-010203-002.bak";
    fs::copy_file(target,older);fs::copy_file(target,newer);
    navigate(6);ListView_SetItemState(g.grid,1,LVIS_SELECTED|LVIS_FOCUSED,LVIS_SELECTED|LVIS_FOCUSED);
    command(BACKUP_RESTORE,0);check(g.restoreArmed,"Arm the selected backup");
    command(RELOAD,0);
    check(g.tab==6 && g.backupIndex==1 && g.backups[1].path==older && g.backupDoc && !g.restoreArmed,
          "Reload refreshes the selected backup preview and cancels the previous restore confirmation");
    navigate(7);command(RELOAD,0);check(g.tab==7,"Reload keeps the help page open");
    const std::string rizia=R"({"currentStoryPack":"StoryPack_Rizia","variables":"Variable={['RiziaDLC.Resources_Budget']=2}"})";
    write(rizia);command(RELOAD,0);
    check(g.tab==0 && textOf(g.search).empty() && g.pages[4].query.empty() && !g.favoritesOnly && !g.changedOnly,
          "A different story at the same path starts with the normal clean view");
    navigate(4);SetWindowTextW(g.search,L"Rizia");fs::copy_file(target,other);
    loadDocument(other);
    check(textOf(g.search).empty() && g.pages[4].query.empty(),"Opening a different save still clears field search");
    for(const auto& item:{newer,older,folder,target,other,root})fs::remove(item);
}

void testChoiceHintsPreference(){
    AppearanceTestRegistry registry;
    check(!live_setup::choiceHintsEnabled(),"Choice previews default to off");
    live_setup::setChoiceHints(true);
    check(live_setup::choiceHintsEnabled(),"Enable hover previews");
    live_setup::setChoiceHints(false);
    check(!live_setup::choiceHintsEnabled(),"Disable hover previews");
    const DWORD invalid=2;
    RegSetKeyValueW(HKEY_CURRENT_USER,Theme::settingsKey,L"ChoiceHints",REG_DWORD,&invalid,sizeof(invalid));
    check(!live_setup::choiceHintsEnabled(),"Unknown hint settings default to off");
}

void testChineseFonts(const fs::path& path) {
    using namespace typography;
    AppearanceTestRegistry registry;
    const auto originalLanguage=i18n::language;
    const auto original=typography::selected;
    check(stored()==Automatic,"Missing Chinese font preference uses automatic selection");
    const DWORD invalid=90;
    RegSetKeyValueW(HKEY_CURRENT_USER,Theme::settingsKey,L"ChineseUIFont",REG_DWORD,&invalid,sizeof(invalid));
    check(stored()==Automatic,"Unknown Chinese font preference uses automatic selection");

    ChineseFamilies simulated{};
    check(effectiveFont(simulated,PingFang)==Automatic,"Missing all optional fonts uses the generic fallback");
    for(auto font:{Noto,System,PingFang}){
        simulated[font]={L"Test font",L"Test font"};
        check(effectiveFont(simulated,Automatic)==font,"Automatic prioritizes PingFang, Windows UI, then Noto");
        check(effectiveFont(simulated,Noto)==Noto,"An installed explicit choice takes priority");
    }
    i18n::setLanguage(0);useChineseFont(Automatic);
    loadDocumentBytes(readFile(path),path,0);
    SetWindowTextW(g.search,L"GovernmentBudget");
    selectRow("BaseGame.GovernmentBudget");
    SetWindowTextW(g.edit,L"79");
    auto* session=g.session.get();
    for(int language:{0,1,2}){
        i18n::setLanguage(language);
        const auto local=chineseFamilies(language);
        auto menu=CreatePopupMenu();
        AppearanceMenuMetrics metrics{96,g.font};
        populateAppearanceMenu(menu,metrics);
        for(auto finish:{glass::Clear,glass::Frosted,glass::Solid}){
            const auto state=GetMenuState(menu,glass::firstFinishCommand+finish,MF_BYCOMMAND);
            check(state!=UINT(-1) && bool(state&MF_CHECKED)==(finish==glass::effectiveFinish()),
                  "The menu checks exactly the finish that is currently visible");
        }
        if(!isChinese(language)){
            check(GetMenuItemCount(menu)==Theme::count+4,"All languages include themes and three material choices");
        }else{
            check(GetMenuItemCount(menu)==Theme::count+5+fontCount,"Both Chinese languages also expose a font section");
            check(metrics.fontNames[Automatic].find(L'（')!=std::wstring::npos,
                  "Automatic selection displays the current fallback");
            for(auto font:{PingFang,Noto,System}){
                const bool present=local[font].text!=nullptr;
                const int cmd=firstFontCommand+font;
                check(((GetMenuState(menu,cmd,MF_BYCOMMAND)&MF_DISABLED)==0)==present,
                      "Menu only enables fonts installed for the selected written language");
                const auto before=typography::selected;
                applyAppearanceCommand(cmd);
                check(typography::selected==(present?font:before) && stored()==typography::selected,
                      "Installed selections persist and unavailable faces cannot be selected");
                if(present){
                    LOGFONTW chosen{};
                    GetObjectW(g.font,sizeof(chosen),&chosen);
                    check(std::wstring(chosen.lfFaceName)==local[font].text,"The editor uses the selected family");
                }else{
                    auto saved=typography::selected;
                    typography::selected=font;
                    auto fallback=CreatePopupMenu();
                    populateAppearanceMenu(fallback,metrics);
                    check((GetMenuState(fallback,firstFontCommand+Automatic,MF_BYCOMMAND)&MF_CHECKED)!=0 &&
                          (GetMenuState(fallback,cmd,MF_BYCOMMAND)&MF_CHECKED)==0,
                          "A previously selected missing face checks its actual automatic fallback");
                    DestroyMenu(fallback);
                    typography::selected=saved;
                }
            }
            applyAppearanceCommand(firstFontCommand+Automatic);
            check(stored()==Automatic,"Users can switch back to automatic");
        }
        DestroyMenu(menu);
    }
    check(g.session.get()==session && textOf(g.edit)==L"79" && g.editingDirty &&
          textOf(g.search)==L"GovernmentBudget","Changing fonts preserves search, session and uncommitted input");
    i18n::setLanguage(originalLanguage);typography::selected=original;fonts();layout();
}

void testTypography(const fs::path& path) {
    loadDocumentBytes(readFile(path),path,0);
    navigate(0);
    const auto originalDpi=g.dpi;
    const int originalTheme=Theme::index(), originalLanguage=i18n::language;
    const auto dc=GetDC(g.win);
    for (const auto dpi : {96u,144u,192u}) {
        g.dpi=dpi;
        SetWindowPos(g.win,nullptr,0,0,px(840),px(650),SWP_NOMOVE|SWP_NOZORDER);
        for (const auto language : {0,1,2,3,4}) {
            i18n::setLanguage(language);
            for (int theme=0;theme<Theme::count;++theme) {
                Theme::use(theme);
                fonts();
                layout();
                for (const auto digits : {g.large,g.compactNumber,g.tableNumber,g.mono}) {
                    auto old=SelectObject(dc,digits);
                    int widths[10]{};
                    const bool measured=GetCharWidth32W(dc,L'0',L'9',widths)!=0;
                    SelectObject(dc,old);
                    const auto range=std::minmax_element(std::begin(widths),std::end(widths));
                    check(measured && *range.first>0 && *range.first==*range.second,
                          "Dashboard, table and input digits retain equal advance widths");
                }
                for (const auto field : {g.search,g.edit}) {
                    auto old=SelectObject(dc,reinterpret_cast<HFONT>(SendMessageW(field,WM_GETFONT,0,0)));
                    TEXTMETRICW metrics{};
                    const bool measured=GetTextMetricsW(dc,&metrics)!=0;
                    SelectObject(dc,old);
                    RECT area{};GetClientRect(field,&area);
                    const auto context=std::string(field==g.search?"Search":"Value")+" input at "+
                        std::to_string(dpi)+" DPI, language "+std::to_string(language)+", theme "+
                        std::to_string(theme)+" requires "+std::to_string(metrics.tmHeight)+
                        "px; available "+std::to_string(area.bottom-area.top)+"px";
                    check(measured && metrics.tmHeight<=area.bottom-area.top,
                          context.c_str());
                }
            }
        }
    }
    g.dpi=96;
    SetWindowPos(g.win,nullptr,0,0,px(680),px(630),SWP_NOMOVE|SWP_NOZORDER);
    for (int language=0;language<static_cast<int>(std::size(i18n::names));++language) {
        i18n::setLanguage(language);fonts();
        for (int tab : {0,4,5}) {
            navigate(tab);
            for (int col : {1,2}) {
                const auto heading=tr(col==1?L"原值":tab==5?L"保存为":L"待保存");
                check(ListView_GetColumnWidth(g.grid,col)>=typography::width(dc,g.small,heading)+px(16),
                      "Original and proposed value headings fit in the compact table");
            }
            if(tab==4)
                check(ListView_GetColumnWidth(g.grid,0)>=px(180) || ListView_GetColumnWidth(g.grid,3)==0,
                      "Compact Advanced gives the field name priority over its type column");
        }
    }
    i18n::setLanguage(9);fonts();navigate(4);
    SetWindowTextW(g.search,L"[\"RiziaDLC.Resources_Budget\"]");
    check(g.selected=="RiziaDLC.Resources_Budget" && ListView_GetColumnWidth(g.grid,3)==0 &&
          textOf(g.desc).find(tr(L"类型")+L" · "+tr(L"数值"))!=std::wstring::npos,
          "Narrow Russian search keeps the numeric type in the selected field details");
    SetFocus(g.grid);dialogTab(false);
    check(GetFocus()==g.desc,"Keyboard navigation reaches the selected field type");
    SendMessageW(g.desc,EM_SETSEL,1,5);
    SetWindowPos(g.win,nullptr,0,0,px(1200),px(790),SWP_NOMOVE|SWP_NOZORDER);
    check(ListView_GetColumnWidth(g.grid,3)>0 && GetFocus()==g.desc &&
          SendMessageW(g.desc,EM_GETSEL,0,0)==MAKELONG(1,5),
          "A wider Advanced page restores Type without resetting the selection in the details");
    i18n::setLanguage(2);fonts();
    SetWindowPos(g.win,nullptr,0,0,px(1160),px(770),SWP_NOMOVE|SWP_NOZORDER);
    for (int theme=0;theme<Theme::count;++theme) {
        Theme::use(theme);updateAppearanceLabel();layout();
        RECT area{};GetClientRect(ctl(APPEARANCE),&area);
        check(typography::width(dc,g.small,textOf(ctl(APPEARANCE)))<=area.right-area.left-px(43),
              "The wide appearance button fits the full English theme name");
    }
    ReleaseDC(g.win,dc);
    g.dpi=originalDpi;i18n::setLanguage(originalLanguage);Theme::use(originalTheme);
    fonts();layout();
}

void testGlassFinishes(){
    // A bright line behind a frosted control should spread continuously,
    // both across a toolbar and down a narrow navigation rail.
    constexpr DWORD reflection=0x00ff783c, diffused=0x0033180c;
    std::array<DWORD,14> stripe{},filtered{};
    stripe[6]=reflection;
    glass::blurLine(stripe.data(),filtered.data(),7,2,2);
    check(filtered==std::array<DWORD,14>{0,0,diffused,0,diffused,0,diffused,0,diffused,0,diffused,0,0,0},
          "Frost spreads a bright detail evenly along the sampled column");
    stripe.fill(reflection);
    glass::blurLine(stripe.data(),filtered.data(),14,1,3);
    check(filtered==stripe,"Uniform light retains its color at both ends of a pane");

    std::array<DWORD,glass::LensMap::cols*glass::LensMap::rows> backdrop{};
    const int stride=glass::LensMap::cols;
    backdrop[1]=0x00ff0000;backdrop[stride]=0x0000ff00;backdrop[stride+1]=0x000000ff;
    check(glass::sampleBackdrop(backdrop,{128,128})==0x00404040,
          "A half-texel bend combines all four backdrop colors without color-channel carry");
    backdrop.back()=0x00708fce;
    check(glass::sampleBackdrop(backdrop,{(glass::LensMap::cols-1)*256,(glass::LensMap::rows-1)*256})==backdrop.back(),
          "The final backdrop texel is preserved at the sampling boundary");
    const auto& optics=glass::lensMap(192,38,19);
    const auto end=optics.samples[(glass::LensMap::rows/3)*stride+2];
    const auto centerPoint=optics.samples[(glass::LensMap::rows/2)*stride+stride/2];
    check(((end.x|end.y)&255)!=0 && centerPoint.x==stride/2*256 && centerPoint.y==glass::LensMap::rows/2*256,
          "The rounded shoulder retains subpixel refraction while the reading area stays undistorted");
    const int originalTheme=Theme::index();
    const auto originalFinish=glass::preferred;
    const bool originalSystem=glass::systemAllows;
    glass::systemAllows=true;
    auto dc=GetDC(g.win);
    glass::Dib sample;
    const bool created=sample.size(dc,150,55);
    ReleaseDC(g.win,dc);
    check(created,"A compatible surface is available for the material check");
    if(created){
        auto center=[&](COLORREF background){
            fill(sample.dc,{0,0,150,55},background);
            glass::surface(sample.dc,{5,5,145,50},Theme::panel,18);
            return GetPixel(sample.dc,75,27);
        };
        for(int theme=0;theme<Theme::count;++theme){
            Theme::use(theme);
            auto transmission=[&](glass::Finish finish){
                glass::preferred=finish;
                const auto dark=center(RGB(0,0,0));
                const auto bright=center(RGB(255,255,255));
                return int(GetGValue(bright))-int(GetGValue(dark));
            };
            const auto clear=transmission(glass::Clear);
            const auto frosted=transmission(glass::Frosted);
            check(clear>frosted && frosted>0,"Frosted transmits less backdrop contrast than clear in every theme");
            check(transmission(glass::Solid)==0 && center(RGB(0,0,0))==Theme::panel,
                  "Solid gives the exact theme surface regardless of its backdrop");
        }
    }
    Theme::use(originalTheme);
    glass::preferred=originalFinish;
    glass::systemAllows=originalSystem;
}

void testFileToolbarGroups(){
    const int originalTheme=Theme::index();
    const auto originalFinish=glass::preferred;
    const bool originalSystem=glass::systemAllows;
    RECT original{};GetWindowRect(g.win,&original);
    const auto buttonBounds=[](int id){
        RECT box{};GetWindowRect(ctl(id),&box);
        MapWindowPoints(nullptr,g.win,reinterpret_cast<POINT*>(&box),2);
        return box;
    };
    for(int width:{680,830,1200}){
        SetWindowPos(g.win,nullptr,0,0,px(width),px(width==680?485:730),SWP_NOMOVE|SWP_NOZORDER);
        layout();
        const auto reload=buttonBounds(RELOAD),folder=buttonBounds(FOLDER);
        const auto open=buttonBounds(OPEN),latest=buttonBounds(LATEST);
        const auto geometry=workspaceGeometry();
        const int previousWidth=std::min(465,geometry.content*62/100);
        const int previousUnit=(previousWidth-18)/10;
        const std::array<int,4> previousWidths={2*previousUnit,2*previousUnit,3*previousUnit,previousWidth-18-7*previousUnit};
        const std::array<RECT,4> buttons={reload,folder,open,latest};
        for(size_t i=0;i<buttons.size();++i)
            check(buttons[i].right-buttons[i].left==px(previousWidths[i]),
                  "Every file command retains its original width at minimum, compact and standard window sizes");
        check(reload.left==px(geometry.left+geometry.content-previousWidth-8) &&
              std::abs(latest.right-px(geometry.left+geometry.content))<=1,
              "The additional room for the glass gap comes entirely from widening the toolbar to the left");
        if(width==1200){
            const int previousLanguage=i18n::language;
            i18n::setLanguage(0);fonts();
            const auto dc=GetDC(g.win);
            for(int id:std::initializer_list<int>{RELOAD,FOLDER,OPEN,LATEST}){
                const auto button=ctl(id);
                const auto bounds=buttonBounds(id);
                const auto caption=tr(uiText.at(button));
                const auto font=id==LATEST && !g.doc?g.emphasis:g.font;
                check(px(22)+typography::width(dc,font,caption)+px(10)<=bounds.right-bounds.left,
                      "At normal Chinese window width every file command fits its icon and complete caption");
            }
            ReleaseDC(g.win,dc);
            i18n::setLanguage(previousLanguage);fonts();
        }
        const int separator=(folder.right+open.left)/2,centerY=(open.top+open.bottom)/2;
        const int localJoin=(reload.right+folder.left)/2,openJoin=(open.right+latest.left)/2;
        check(open.left-folder.right>folder.left-reload.right+px(12) &&
              open.left-folder.right>latest.left-open.right+px(12),
              "Actual file command positions give the two related pairs distinct spacing");
        RECT client{};GetClientRect(g.win,&client);
        glass::Dib canvas,toolbar;
        check(canvas.size(nullptr,client.right,client.bottom) && toolbar.size(nullptr,client.right,client.bottom),
              "Create matching toolbar and unadorned workspace surfaces");
        for(int theme=0;theme<Theme::count;++theme){
            Theme::use(theme);
            for(int mode=0;mode<4;++mode){
                glass::systemAllows=mode!=3;
                glass::preferred=mode==1?glass::Frosted:mode==2?glass::Solid:glass::Clear;
                glass::wash(canvas.dc,client,Theme::bg);
                drawWorkspaceBackdrop(toolbar.dc,client,workspaceGeometry());
                const auto isCanvas=[&](int x,int y){return GetPixel(canvas.dc,x,y)==GetPixel(toolbar.dc,x,y);};
                bool exposed=true;
                for(int y=centerY-px(10);y<=centerY+px(10);++y)
                    for(int x=separator-px(1);x<=separator+px(1);++x)
                        exposed=exposed && isCanvas(x,y);
                check(exposed,"Real canvas stays visible through the gap in every theme and transparency mode");
                for(int join:{localJoin,openJoin}){
                    int painted=0;
                    for(int y=centerY-px(8);y<=centerY+px(8);++y)painted+=!isCanvas(join,y);
                    check(painted>=px(4),"Adjacent commands within each group share one continuous material");
                }
            }
        }
    }
    Theme::use(originalTheme);glass::preferred=originalFinish;glass::systemAllows=originalSystem;
    SetWindowPos(g.win,nullptr,0,0,original.right-original.left,original.bottom-original.top,SWP_NOMOVE|SWP_NOZORDER);
    layout();
}

void testRailMotion(){
    const int originalTab=g.tab;
    const auto finish=glass::preferred;
    const bool system=glass::systemAllows,motion=glass::motionAllowed;
    RECT window{};
    GetWindowRect(g.win,&window);
    navigate(0);
    glass::systemAllows=true;glass::motionAllowed=true;glass::preferred=glass::Clear;
    railMotion::begin(0,1);
    check(!railMotion::slide.active,"A hidden workspace starts with its selection already in place");
    SetWindowPos(g.win,nullptr,-24000,-24000,0,0,SWP_NOSIZE|SWP_NOZORDER|SWP_NOACTIVATE);
    ShowWindow(g.win,SW_SHOWNOACTIVATE);
    for(int width:{1160,680}){
        SetWindowPos(g.win,nullptr,0,0,px(width),px(650),SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE);
        navigate(0);
        railMotion::settle();
        const auto from=railMotion::lensBounds(ctl(NAV_BASE)),to=railMotion::lensBounds(ctl(NAV_BASE+1));
        navigate(1);
        auto& slide=railMotion::slide;
        check(slide.active && g.tab==1 && EqualRect(&from,&slide.frame),
              "Adjacent navigation changes page immediately and starts its lens at the previous button");
        railMotion::advance(slide.since+railMotion::duration/2);
        check(slide.frame.top>from.top && slide.frame.top<to.top,"The lens passes through the rail between the two buttons");
        glass::Dib image;
        RECT parent{};
        GetClientRect(g.win,&parent);
        check(image.size(nullptr,parent.right,parent.bottom),"Create an offscreen rail for the moving selection");
        const LONG topX=to.left+(to.right-to.left)*3/10,bottomX=to.left+(to.right-to.left)*7/10;
        fill(image.dc,to,Theme::sidebar);
        glass::tintSegment(image.dc,to,(to.bottom-to.top)/2,Theme::accent,35);
        const auto flatTop=GetPixel(image.dc,topX,to.top),flatBottom=GetPixel(image.dc,bottomX,to.bottom-1),
                   flatCenter=GetPixel(image.dc,topX,(to.top+to.bottom)/2);
        fill(image.dc,to,Theme::sidebar);
        railMotion::selectionLens(image.dc,to,35);
        check(GetPixel(image.dc,topX,to.top)!=flatTop && GetPixel(image.dc,bottomX,to.bottom-1)!=flatBottom &&
              GetPixel(image.dc,topX,(to.top+to.bottom)/2)==flatCenter,
              "The selected lens gains a localized reflection and lower edge while preserving its reading surface");
        const LONG x=(slide.frame.left+slide.frame.right)/2;
        auto sample=[&](HWND surface,LONG y){
            POINT pt{x,y};
            MapWindowPoints(g.win,surface,&pt,1);
            paintWorkspaceChildBackdrop(image.dc,surface);
            return GetPixel(image.dc,pt.x,pt.y);
        };
        for(const auto [surface,y]:{std::pair<HWND,LONG>{ctl(NAV_BASE),from.bottom-1},
                     {g.win,(from.bottom+to.top)/2},{ctl(NAV_BASE+1),to.top+1}}){
            const auto illuminated=sample(surface,y);
            slide.active=false;
            const auto idle=sample(surface,y);
            slide.active=true;
            check(illuminated!=idle,"The same moving pigment crosses each child and the exposed parent gap");
        }
        DRAWITEMSTRUCT row{};
        row.CtlType=ODT_BUTTON;row.itemAction=ODA_DRAWENTIRE;
        row.CtlID=NAV_BASE;row.hwndItem=ctl(row.CtlID);row.hDC=image.dc;
        GetClientRect(row.hwndItem,&row.rcItem);
        const auto sentinel=RGB(221,7,184);
        fill(image.dc,parent,sentinel);
        const int rowX=row.rcItem.right/2;
        check(SendMessageW(row.hwndItem,WM_ERASEBKGND,reinterpret_cast<WPARAM>(image.dc),0)!=0 &&
              GetPixel(image.dc,rowX,row.rcItem.bottom/2)==sentinel,
              "A navigation button preserves its last frame until its entire next frame is composed");
        drawButton(&row);
        check(GetPixel(image.dc,rowX,row.rcItem.bottom+1)==sentinel,
              "An owner-draw DC extending beneath a button never paints into the next row");
        if(width>1000){
            row.CtlID=NAV_BASE+1;row.hwndItem=ctl(row.CtlID);
            auto ink=[&](){
                int count=0;
                for(int y=row.rcItem.bottom/4;y<row.rcItem.bottom*3/4;++y)
                    for(int x=px(42);x<row.rcItem.right-px(5);++x)
                        if(GetPixel(image.dc,x,y)==Theme::sideText)++count;
                return count;
            };
            slide.active=false;drawButton(&row);
            const int stationary=ink();
            slide.active=true;
            const int clip=SaveDC(image.dc);
            IntersectClipRect(image.dc,0,0,row.rcItem.right,row.rcItem.bottom/2);
            drawButton(&row);
            RestoreDC(image.dc,clip);
            check(stationary>0 && ink()==stationary,
                  "A partial mid-slide paint preserves the complete selected label on both sides of the clip");
        }
        const auto midway=slide.frame;
        navigate(0);
        check(slide.active && EqualRect(&midway,&slide.frame),"Rapid reversal starts from the actual rendered position");
        railMotion::advance(slide.since+railMotion::duration);
        check(!slide.active,"A completed transition releases the timer and returns to static painting");
    }
    railMotion::begin(0,1);
    SendMessageW(g.win,WM_SIZE,0,0);
    check(!railMotion::slide.active,"Resizing the rail settles an in-flight selection immediately");
    railMotion::begin(4,5);
    check(!railMotion::slide.active,"Navigation across group headings does not animate");
    railMotion::begin(0,3);
    check(!railMotion::slide.active,"A distant selection lands directly in its destination");
    for(int mode:{0,1,2}){
        glass::preferred=mode==0?glass::Solid:glass::Clear;
        glass::motionAllowed=mode!=1;glass::systemAllows=mode!=2;
        railMotion::begin(0,1);
        check(!railMotion::slide.active,"Solid, reduced motion and suppressed transparency settle immediately");
    }
    ShowWindow(g.win,SW_HIDE);
    SetWindowPos(g.win,nullptr,window.left,window.top,window.right-window.left,window.bottom-window.top,SWP_NOZORDER|SWP_NOACTIVATE);
    glass::preferred=finish;glass::motionAllowed=motion;glass::systemAllows=system;
    navigate(originalTab);
}

void testGuideSegments(){
    const int originalTheme=Theme::index(),originalTab=g.tab;
    const auto originalFinish=glass::preferred;
    const bool originalSystem=glass::systemAllows,originalLicense=g.licenseMode;
    navigate(7);
    RECT bounds{};
    GetClientRect(ctl(HELP_USAGE),&bounds);
    glass::Dib image;
    check(image.size(nullptr,bounds.right,bounds.bottom),"Create a surface the size of a guide segment");
    auto segmentColor=[&](int id){
        DRAWITEMSTRUCT item{};
        item.CtlType=ODT_BUTTON;item.CtlID=id;item.hwndItem=ctl(id);
        item.itemAction=ODA_DRAWENTIRE;item.hDC=image.dc;item.rcItem=bounds;
        drawButton(&item);
        return GetPixel(image.dc,px(10),bounds.bottom/2);
    };
    auto labelContrast=[&](int id){
        const auto ink=GetTextColor(image.dc);
        const auto button=ctl(id);
        const auto label=textOf(button);
        const int halfWidth=typography::width(image.dc,g.emphasis,label)/2;
        const int centerX=bounds.right/2,centerY=bounds.bottom/2;
        // Repaint without glyphs to measure the actual glass beneath the caption.
        rawText(button,L"");segmentColor(id);rawText(button,label);
        double minimum=21.;
        for(int y=centerY-px(5);y<=centerY+px(5);y+=std::max(1,px(2)))
            for(int x=centerX-halfWidth;x<=centerX+halfWidth;x+=std::max(1,px(2)))
                minimum=std::min(minimum,textContrast(ink,GetPixel(image.dc,x,y)));
        return minimum;
    };
    for(int theme=0;theme<Theme::count;++theme){
        Theme::use(theme);
        glass::systemAllows=true;
        for(auto finish:{glass::Clear,glass::Frosted,glass::Solid}){
            glass::preferred=finish;
            for(int id:{HELP_USAGE,HELP_LICENSES}){
                command(id==HELP_USAGE?HELP_LICENSES:HELP_USAGE,BN_CLICKED);
                const auto idle=segmentColor(id);
                command(id,BN_CLICKED);
                const auto active=segmentColor(id);
                check(idle!=active,"Switching pages changes each guide segment's visible selection");
                const auto contrast=labelContrast(id);
                if(contrast<4.5)std::cerr<<"Guide theme "<<theme<<", finish "<<finish<<", control "<<id
                                        <<", surface "<<active<<", contrast "<<contrast<<"\n";
                check(contrast>=4.5,"The selected guide label contrasts with its rendered surface");
            }
        }
        glass::preferred=glass::Clear;
        glass::systemAllows=false;
        const auto fallback=segmentColor(HELP_LICENSES);
        check(fallback==Theme::accent && labelContrast(HELP_LICENSES)>=4.5,
              "System-suppressed transparency keeps an opaque, legible guide selection");
    }
    Theme::use(originalTheme);
    glass::systemAllows=originalSystem;glass::preferred=originalFinish;
    command(originalLicense?HELP_LICENSES:HELP_USAGE,BN_CLICKED);
    navigate(originalTab);
}

void testAppearance(const fs::path& path){
    AppearanceTestRegistry registry;
    Theme::load();
    check(Theme::index()==2,"A new user starts with Fjord");
    glass::refreshSettings();
    testGlassFinishes();
    testFileToolbarGroups();
    testGuideSegments();
    check(glass::preferred==glass::Clear,"A new profile uses the clear finish by default");
    auto appearanceButton=ctl(APPEARANCE);
    SendMessageW(appearanceButton,WM_MOUSEMOVE,0,MAKELPARAM(5,6));
    check(glassPointer(appearanceButton).x==5 && glassPointer(appearanceButton).y==6,
          "A pointer entering a button locates its reflection in client coordinates");
    if(glass::followsPointer()){
        SendMessageW(appearanceButton,WM_MOUSEMOVE,0,MAKELPARAM(33,9));
        check(glassPointer(appearanceButton).x==33,"The light follows the pointer across one control");
    }
    const auto previousPosition=glassPointer(appearanceButton);
    const bool previousMotion=glass::motionAllowed;
    glass::motionAllowed=false;
    SendMessageW(appearanceButton,WM_MOUSEMOVE,0,MAKELPARAM(46,12));
    check(glassPointer(appearanceButton).x==previousPosition.x && !glass::followsPointer(),
          "Reduced motion keeps the hover state without tracking a moving reflection");
    glass::motionAllowed=previousMotion;
    SendMessageW(appearanceButton,WM_MOUSELEAVE,0,0);
    check(!GetPropW(appearanceButton,L"RiziaHover") && pointerButton!=appearanceButton,
          "Leaving a control clears its hover and its light source");
    const int languageBefore=i18n::language;
    for(int lang=0;lang<static_cast<int>(std::size(i18n::names));++lang){
        i18n::setLanguage(lang);
        std::set<std::wstring> names;
        for(int index=0;index<Theme::count;++index)names.insert(Theme::name(index));
        check(*Theme::label() && names.size()==Theme::count && !names.count(L""),
              "Each supported language has four distinct named appearances");
        std::set<std::wstring> finishes;
        for(auto finish:{glass::Clear,glass::Frosted,glass::Solid})finishes.insert(glass::finishLabel(finish));
        check(finishes.size()==3 && !finishes.count(L""),"Each language has three distinct material choices");
    }
    i18n::setLanguage(languageBefore);
    loadDocumentBytes(readFile(path),path,0);
    SetWindowTextW(g.search,L"GovernmentBudget");
    const std::string budget="BaseGame.GovernmentBudget";
    selectRow(budget);
    SetWindowTextW(g.edit,L"43");
    check(applyInput(),"Stage a budget edit before changing the appearance");
    SetWindowTextW(g.edit,L"unfinished");
    auto* session=g.session.get();
    applyAppearanceCommand(glass::firstFinishCommand+glass::Solid);
    glass::refreshSettings();
    check(glass::preferred==glass::Solid && !glass::enabled() && Theme::index()==Theme::fjordIndex,
          "Turning off the material persists independently of the color theme");
    applyAppearanceCommand(glass::firstFinishCommand+glass::Frosted);
    glass::refreshSettings();
    check(glass::preferred==glass::Frosted && g.session.get()==session && pending().at(budget)=="43" &&
          g.editingDirty && textOf(g.edit)==L"unfinished","Switching to frosted glass persists and preserves the active field draft");
    const wchar_t* personalization=L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize";
    DWORD opaque=0;
    RegSetKeyValueW(HKEY_CURRENT_USER,personalization,L"EnableTransparency",REG_DWORD,&opaque,sizeof(opaque));
    glass::refreshSettings();
    check(glass::effectiveFinish()==glass::Solid && glass::preferred==glass::Frosted,
          "Windows can suppress glass without replacing the saved finish");
    RegDeleteKeyValueW(HKEY_CURRENT_USER,personalization,L"EnableTransparency");
    glass::refreshSettings();
    check(glass::effectiveFinish()==glass::Frosted || !glass::systemAllows,
          "Restoring system transparency recovers the chosen material");
    applyAppearanceCommand(glass::firstFinishCommand+glass::Clear);
    glass::refreshSettings();
    check(glass::preferred==glass::Clear,"The original clear finish can be selected again");
    for(int index:{1,2,3,0}){
        applyAppearance(index);
        check(Theme::index()==index,"The selected appearance applies immediately");
        check(textContrast(Theme::muted,Theme::head)>=4.5,"Column headings stay readable");
        check(textContrast(Theme::accentInk,Theme::select)>=4.5,"Selected rows stay readable");
        check(textContrast(Theme::sideText,Theme::sideHover)>=4.5,"Hovered sidebar labels stay readable");
        check(textContrast(Theme::onAccent,Theme::accent)>=4.5 &&
              textContrast(Theme::onAccent,Theme::accentHover)>=4.5,"Primary button text stays readable");
        check(g.session.get()==session && pending().at(budget)=="43" && g.session->canUndo(),
              "Switching appearance preserves edits and undo history");
        check(g.selected==budget && textOf(g.search)==L"GovernmentBudget" &&
              textOf(g.edit)==L"unfinished" && g.editingDirty,
              "Switching appearance preserves the search, selection and uncommitted draft");
        DWORD saved=99,size=sizeof(saved);
        check(RegGetValueW(HKEY_CURRENT_USER,L"Software\\SuzerainSaveStudio",L"Appearance",
                           RRF_RT_REG_DWORD,nullptr,&saved,&size)==ERROR_SUCCESS && saved==DWORD(index),
              "The desktop and game panel share the appearance preference");
        Theme::use((index+1)%Theme::count);
        Theme::load();
        check(Theme::index()==index,"Reopening uses the saved appearance");
    }
    const DWORD invalid=99;
    RegSetKeyValueW(HKEY_CURRENT_USER,L"Software\\SuzerainSaveStudio",L"Appearance",REG_DWORD,&invalid,sizeof(invalid));
    Theme::load();
    check(Theme::index()==2,"An unsupported saved theme falls back to Fjord");
    const wchar_t wrongType[]=L"3";
    RegSetKeyValueW(HKEY_CURRENT_USER,L"Software\\SuzerainSaveStudio",L"Appearance",
                    REG_SZ,wrongType,sizeof(wrongType));
    Theme::load();
    check(Theme::index()==2,"An invalid preference type falls back to Fjord");
}

void testFavorites(const fs::path& mainPath,const fs::path& riziaPath){
    AppearanceTestRegistry registry;
    const std::string budget="BaseGame.GovernmentBudget", event="BaseGame.BranchChoice";
    const std::string newer=R"({"currentStoryPack":"StoryPack_Main","variables":"Variable={[\"BaseGame.GovernmentBudget\"]=7,[\"BaseGame.BranchChoice\"]=true}"})";
    loadDocumentBytes(newer,{},0);
    navigate(0);
    selectRow(budget);
    SetWindowTextW(g.edit,L"12");
    command(FIELD_FAVORITE,0);
    check(textOf(g.edit)==L"12"&&g.editingDirty&&pending().empty(),"Favoriting preserves a live unsaved draft");
    command(UNDOONE,0);
    navigate(4);
    command(FILTER_FAVORITES,0);
    check(g.rows==std::vector<std::string>{budget}&&textOf(ctl(FIELD_FAVORITE))==tr(L"取消收藏"),
          "A curated favorite appears in advanced fields with its current state");
    command(FILTER_FAVORITES,0);
    selectRow(event);command(FIELD_FAVORITE,0);
    check(pending().empty()&&!g.session->canUndo(),"An advanced boolean favorite is separate from edit history");
    loadDocumentBytes(readFile(mainPath),mainPath,0);
    command(FILTER_FAVORITES,0);
    check(g.rows==std::vector<std::string>{budget}&&g.favorites.count(event),"Older save hides missing fields without forgetting them");
    SetWindowTextW(g.search,L"GB");
    check(g.rows==std::vector<std::string>{budget},"A favorited balance can be found by its guide abbreviation");
    SetWindowTextW(g.search,L"PW");
    check(g.rows.empty(),"An abbreviation cannot bypass the favorites filter");
    SetWindowTextW(g.search,L"");
    command(FIELD_FAVORITE,0);
    check(g.rows.empty()&&!IsWindowEnabled(ctl(FIELD_FAVORITE)),"Removing the last visible favorite updates selection and edit controls");
    loadDocumentBytes(readFile(riziaPath),riziaPath,0);
    command(FILTER_FAVORITES,0);
    check(g.rows.empty()&&g.favorites.empty(),"Another campaign starts with its own favorites");
    loadDocumentBytes(newer,{},0);
    command(FILTER_FAVORITES,0);
    check(g.rows==std::vector<std::string>{event},"Reopened campaign recovers the advanced-only favorite");
    command(FIELD_FAVORITE,0);
    check(g.rows.empty()&&pending().empty()&&!g.session->canUndo(),"Advanced-only favorite can be removed without changing the save");
}

void testSearch(const fs::path& path){
    loadDocumentBytes(readFile(path),path,0);
    const std::string budget="BaseGame.GovernmentBudget";
    SetWindowTextW(g.search,L"pW");
    check(g.rows==std::vector<std::string>{"BaseGame.PersonalWealth"},"PW finds only the wealth balance on the demo economy page");
    SetWindowTextW(g.search,L"gb");
    check(g.rows==std::vector<std::string>{budget},"GB finds only the budget balance on the demo economy page");
    SetWindowTextW(g.search,L"");
    selectRow(budget);
    SetWindowTextW(g.edit,L"43");
    SetWindowTextW(g.search,L"government 预算");
    check(pending().at(budget)=="43","Filtering safely stages an active numeric edit");
    check(g.selected==budget,"Matching selected field remains selected");
    SetWindowTextW(g.search,L"MAX　预算");
    check(g.rows.size()==1&&g.selected=="BaseGame.Sordland_HUDStat_GovernmentBudget_Max",
          "Reordered raw-key and Chinese tokens match on a named page");
    const auto economySelection=g.selected;
    navigate(1);
    check(textOf(g.search).empty()&&!g.rows.empty(),"Different pages have independent filters");
    navigate(0);
    check(textOf(g.search)==L"MAX　预算"&&g.selected==economySelection,"Returning restores the query and row");
    SetWindowTextW(g.search,L"zzzzzz");
    check(g.rows.empty()&&g.selected.empty()&&!IsWindowEnabled(g.edit),"Empty search results disable editing");
    SetWindowTextW(g.search,L"");
    check(g.selected==budget,"Clearing a filter restores the preferred selection");
    SetWindowTextW(g.edit,L"invalid");
    const auto timer=SetTimer(nullptr,0,50,dismissValidationWarning);
    check(timer!=0,"Install validation-dialog timer for invalid input test");
    SetWindowTextW(g.search,L"trade");
    KillTimer(nullptr,timer);
    check(g.selected==budget&&textOf(g.edit)==L"invalid"&&g.editingDirty,"Rejected draft remains in the active editor");
    check(textOf(g.search).empty()&&g.pages[0].query.empty()&&pending().at(budget)=="43",
          "Rejected draft restores both the text and results of the previous query");
    SetWindowTextW(g.edit,L"44");

    navigate(4);
    SetWindowTextW(g.search,L"budget 预算 MAX");
    check(g.rows.size()==1&&g.selected==economySelection,"Advanced search accepts mixed unordered tokens");
    command(FILTER_CHANGED,0);
    check(g.rows.empty(),"Pending-only and text filters intersect");
    navigate(0);
    check(!g.changedOnly&&!g.rows.empty(),"Pending-only filtering is scoped to its page");
    navigate(4);
    check(g.changedOnly&&g.rows.empty(),"Returning restores the pending-only filter");
    SetWindowTextW(g.search,L"预算 gB");
    check(g.rows==std::vector<std::string>{budget},"A mixed-language GB query finds the pending budget on the advanced page");
    SetWindowTextW(g.search,L"PW");
    check(g.rows.empty(),"An abbreviation cannot bypass the pending-only filter");
    SetWindowTextW(g.search,L"budget 预算 MAX");
    command(FILTER_CHANGED,0);
    i18n::setLanguage(2);g.captions.clear();refresh();
    check(g.rows.size()==1&&g.selected==economySelection,"Chinese search works in English UI");
    const auto beforePaste = pending();
    for (auto query : {LR"(["BaseGame.GovernmentBudget"]=)", LR"([\"BaseGame.GovernmentBudget\"]=-5,)",
                       L"  BaseGame.GovernmentBudget = 500  "}) {
        SetWindowTextW(g.search,query);
        check(g.rows.size()==1 && g.selected==budget,"A copied guide assignment finds only its exact key");
    }
    check(pending()==beforePaste,"The value in a pasted search never edits the save");
    SetWindowTextW(g.search,LR"(["BaseGame.GovernmentBud"]=)");
    check(g.rows.empty(),"A wrapped incomplete key does not select a similarly named field");
    SetWindowTextW(g.search,L"GovernmentBud");
    check(g.rows.size()>1,"An ordinary keyword keeps matching several fields");
    const std::string collision=R"({"currentStoryPack":"StoryPack_Main","variables":"Variable={['BaseGame.RumburgBorder']=1,['BaseGame.GovernmentBudget']=3}"})";
    loadDocumentBytes(collision,{},0);
    navigate(4);
    SetWindowTextW(g.search,L"GB");
    check(g.rows==std::vector<std::string>{budget,"BaseGame.RumburgBorder"},
          "Advanced search lists the balance first and keeps raw keys containing GB");
    i18n::setLanguage(0);
}

void testExactFieldSearch(const fs::path& samples){
    const auto original=readFile(samples/"demo_rizia.json");
    const std::string stock="RiziaDLC.Resources_Budget",income=stock+"ModifiersTotal";
    loadDocumentBytes(original,{},0);
    navigate(0);
    selectRow(income);
    SetWindowTextW(g.search,L" RiziaDLC.Resources_Budget ");
    check(g.rows==std::vector<std::string>{stock} && g.selected==stock && textOf(g.edit)==L"10",
          "An exact stock key replaces a preferred income row, even on the resource page");
    SetWindowTextW(g.edit,L"11");
    navigate(5);
    check(g.review==rizia::ChangeMap{{stock,"11"}} && effective(income)=="6",
          "Review contains the intended budget balance and no change to income");
    command(REVIEW_REVERT,0);
    check(pending().empty() && g.doc->render({})==original,"The exact-key edit can be reverted losslessly");
    navigate(4);
    selectRow(income);
    SetWindowTextW(g.edit,L"7");
    SetWindowTextW(g.search,wide(stock).c_str());
    check(g.rows==std::vector<std::string>{stock} && pending()==rizia::ChangeMap{{income,"7"}},
          "Switching to an exact key stages an existing draft on its original field");
    command(FILTER_CHANGED,0);
    check(g.rows.empty(),"A filtered stock key cannot fall back to its pending income sibling");
    command(FILTER_CHANGED,0);
    const auto favorites=g.favorites;
    g.favorites={income};
    command(FILTER_FAVORITES,0);
    check(g.rows.empty(),"A filtered stock key cannot fall back to a favorite sibling");
    command(FILTER_FAVORITES,0);
    g.favorites=favorites;
    for(auto prefix:{L"RiziaDLC.Resources_Budge",LR"(["RiziaDLC.Resources_Budget)"}) {
        SetWindowTextW(g.search,prefix);
        check(g.rows==std::vector<std::string>{stock,income},"Partial and open quoted searches still find the family");
    }
    loadDocumentBytes(readFile(samples/"fixture_all_main.json"),{},0);
    navigate(4);
    for(const std::string key:{"BaseGame.Agnolia_TradeDeal","BaseGame.Wehlen_TradeDeal","BaseGame.Rumburg_War"}){
        SetWindowTextW(g.search,wide(key).c_str());
        check(g.rows==std::vector<std::string>{key} && g.selected==key && g.doc->find(key)->is_bool,
              "An exact boolean key excludes the similarly spelled negotiation or performance score");
    }
    loadDocumentBytes(readFile(samples/"demo_neutral_lens.json"),{},0);
    navigate(4);
    SetWindowTextW(g.search,L"MediaStory.TV_Budget");
    check(g.rows==std::vector<std::string>{"MediaStory.TV_Budget"} && textOf(g.edit)==L"4",
          "An exact TV budget search excludes the lower and upper bounds");
    navigate(2);
    SetWindowTextW(g.search,L"MediaStory.TV_Budget");
    check(g.rows.empty(),"An exact key does not expose another category's fields");
}

void testSordlandGuideSearch(const fs::path& path){
    const int language=i18n::language;
    const std::string budget="BaseGame.GovernmentBudget",score="BaseGame.Economy",wealth="BaseGame.PersonalWealth";
    const auto bytes=readFile(path);
    for(int lang:{0,2}){
        i18n::setLanguage(lang);
        loadDocumentBytes(bytes,{},0);
        for(int page:{0,4}){
            navigate(page);
            for(const auto& [query,key]:std::initializer_list<std::pair<const wchar_t*,std::string>>{
                    {L"+2 GB",budget},{L"-5GB",budget},{L"4gb",budget},{L"3PW",wealth},{L"  +2 pw ",wealth},
                    {L"ED",score},{L"20ED",score},{L"-1 ED",score},{L"\u221212\u00a0ed",score},
                    {L"Economic Development",score},{L"经济发展",score}}){
                SetWindowTextW(g.search,query);
                check(g.rows==std::vector<std::string>{key} && g.selected==key &&
                      textOf(g.edit)==wide(g.doc->find(key)->value),
                      "Sordland guide searches select the saved balance or score without applying the amount");
            }
            SetWindowTextW(g.search,L"Education");
            check(g.selected=="BaseGame.Education","Longer words containing ED still work");
            SetWindowTextW(g.search,L"+2 GB");
            command(FILTER_CHANGED,0);
            check(g.rows.empty(),"Amount queries respect the pending-only filter");
            command(FILTER_CHANGED,0);
        }
        for(auto text:{L"+2 GB extra",L"2.5GB",L"+1ED+2GB",L"+3PWs",L"-2 EPT"}){
            SetWindowTextW(g.search,text);
            check(g.rows.empty(),"Only whole Sordland guide tokens identify resource fields");
        }
        check(!g.session->canUndo() && pending().empty() && g.doc->render({})==bytes,
              "Guide searches never create edits or history");
    }
    i18n::setLanguage(language);
}

void testPortugueseFieldSearch(const fs::path& mainPath,const fs::path& riziaPath){
    const int previousLanguage=i18n::language;
    i18n::setLanguage(8);fonts();
    for(const auto& path:{mainPath,riziaPath}){
        loadDocumentBytes(readFile(path),path,0);
        for(int page:{0,4}){
            navigate(page);
            SetWindowTextW(g.search,L"Orçamento");
            const auto budgetRows=g.rows;
            check(budgetRows.size()==3,"The Portuguese budget label finds three fields in each sample");
            for(const auto* query:{L"ORCAMENTO",L"Orc\u0327amento"}){
                SetWindowTextW(g.search,query);
                check(g.rows==budgetRows,"Budget rows retain their order with unaccented or decomposed Portuguese spelling");
            }
            SetWindowTextW(g.search,isBase()?L"pessoal Patrimonio":L"ma\u0301ximo orcamento");
            const std::string expected=isBase()?"BaseGame.PersonalWealth":"RiziaDLC.Rizia_HUDStat_Budget_Max";
            check(g.rows==std::vector<std::string>{expected},"A reordered Portuguese query selects the requested field");
        }
        if(isBase()){
            const auto bounds=[](HWND h){RECT r{};GetWindowRect(h,&r);return r;};
            const RECT window=bounds(g.win);
            SetWindowTextW(g.search,L"Orcamento");
            for(const auto size:{SIZE{800,620},SIZE{680,485}}){
                SetWindowPos(g.win,nullptr,0,0,px(size.cx),px(size.cy),SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE);
                selectRow("BaseGame.GovernmentBudget");
                const auto shortTitle=bounds(g.name);
                selectRow("BaseGame.Sordland_HUDStat_GovernmentBudget_Max");
                const auto longTitle=bounds(g.name);
                RECT text{0,0,longTitle.right-longTitle.left,0};
                auto dc=GetDC(g.name);
                auto old=SelectObject(dc,g.bold);
                DrawTextW(dc,L"Orçamento: máximo exibido",-1,&text,DT_WORDBREAK|DT_NOPREFIX|DT_CALCRECT);
                SelectObject(dc,old);ReleaseDC(g.name,dc);
                check(textOf(g.name)==L"Orçamento: máximo exibido" && text.bottom<=longTitle.bottom-longTitle.top &&
                      longTitle.bottom<=bounds(g.oldValue).top,"The selected Portuguese title wraps in full above the original value");
                check(bounds(ctl(APPLY)).bottom<=bounds(ctl(COPY_KEY)).top &&
                      bounds(ctl(COPY_KEY)).bottom<=bounds(g.desc).top && bounds(g.desc).bottom<=bounds(g.notice).top,
                      "Wrapping a title leaves the field actions and notes above the status bar");
                selectRow("BaseGame.GovernmentBudget");
                check(bounds(g.name).bottom==shortTitle.bottom,"Returning to a shorter field restores its inspector spacing");
            }
            SetWindowPos(g.win,nullptr,0,0,window.right-window.left,window.bottom-window.top,SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE);
            SetWindowTextW(g.search,L"[\"BaseGame.GovérnmentBudget\"]=12");
            check(g.rows.empty(),"Accents in a pasted assignment do not alias another raw key");
        }
        check(pending().empty() && !g.session->canUndo(),"Searching localized fields leaves the edit history empty");
    }
    i18n::setLanguage(previousLanguage);fonts();
}

void testGuidePrefixSearch(const fs::path& path){
    const auto bytes=readFile(path);
    loadDocumentBytes(bytes,path,0);
    navigate(4);
    const std::string hugo="RiziaDLC.Relations_Hugo";
    selectRow(hugo);
    SetWindowTextW(g.edit,L"17");
    const rizia::ChangeMap expectedEdits{{hugo,"17"}};
    const std::set<std::string> relatives{
        "RiziaDLC.Relations_Estela",hugo,"RiziaDLC.Relations_Lucita_Romance",
        "RiziaDLC.Relations_Pabel","RiziaDLC.Relations_Sal","RiziaDLC.Relations_Titus","RiziaDLC.Relations_Vina"};
    for(const auto* query:{LR"([\"RiziaDLC.Relations_)",LR"(["rIzIaDlC.rELATIONS_)",LR"(['RiziaDLC.Relations_)"}) {
        SetWindowTextW(g.search,query);
        check(g.rows.size()==relatives.size() && std::set<std::string>(g.rows.begin(),g.rows.end())==relatives,
              "An open quoted guide prefix finds every matching relation in the Rizia demo");
        check(g.selected==hugo && pending()==expectedEdits,"Prefix search keeps the selected relation and its edit");
    }
    command(FILTER_CHANGED,0);
    check(g.rows==std::vector<std::string>{hugo},"The pending-only filter also applies to pasted field prefixes");
    command(FILTER_CHANGED,0);

    const std::string budget="RiziaDLC.Resources_Budget";
    SetWindowTextW(g.search,LR"(["RiziaDLC.Resources_Budget)");
    check(g.rows==std::vector<std::string>{budget,budget+"ModifiersTotal"},
          "An open prefix can match both an entire field name and its longer sibling");
    SetWindowTextW(g.search,LR"(["RiziaDLC.Resources_Budget"])");
    check(g.rows==std::vector<std::string>{budget},"Closing the quoted key excludes its longer sibling");
    for(const auto* query:{LR"(["RiziaDLC.Relations_"])",LR"([\"RiziaDLC.Relations_\"]=90)",LR"(["BaseGame.Relations_)"}) {
        SetWindowTextW(g.search,query);
        check(g.rows.empty(),"A closed partial key or an open prefix from a different campaign shows no results");
    }
    SetWindowTextW(g.search,LR"([\"RiziaDLC.Relations_Hugo\"]=-99)");
    check(g.rows==std::vector<std::string>{hugo} && pending()==expectedEdits,"A complete guide assignment finds Hugo without applying its value");
    navigate(0);
    SetWindowTextW(g.search,LR"(["RiziaDLC.Relations_)");
    check(g.rows.empty(),"A quoted relation prefix respects the economy page's field list");
    navigate(4);
    check(g.session->undo() && pending().empty() && !g.session->canUndo() && g.doc->render({})==bytes,
          "Searching and toggling filters add no undo steps and preserve the original demo");
}

void testResourceSearch(const fs::path& path){
    i18n::setLanguage(0);
    loadDocumentBytes(readFile(path),path,0);
    navigate(0);
    auto findOne = [&](const wchar_t* query, const char* key) {
        SetWindowTextW(g.search,query);
        const auto description = "Resource query " + utf8(query) + " should select " + key +
            " (matches=" + std::to_string(g.rows.size()) + ", selection=" + g.selected + ")";
        check(g.rows.size()==1 && g.selected==key, description.c_str());
    };
    SetWindowTextW(g.search,L"GB");
    check(g.rows.empty(),"Sordland's budget abbreviation does not select the Rizia budget");
    findOne(L"现有权威",riziaResources[1].stock);
    findOne(L"最大预算",riziaResources[0].cap);
    findOne(L"每回合能源收入",riziaResources[2].turnTotal);
    check(textOf(g.desc).find(L"可能重算")!=std::wstring::npos &&
          textOf(g.desc).find(L"未列出")!=std::wstring::npos,
          "A save without individual income modifiers explains their absence");
    i18n::setLanguage(2);g.captions.clear();refresh();
    findOne(L"per turn energy",riziaResources[2].turnTotal);
    check(textOf(g.desc).find(L"no individual modifiers")!=std::wstring::npos,
          "English inspector explains missing modifier data");
    i18n::setLanguage(1);g.captions.clear();refresh();
    findOne(L"預算餘額",riziaResources[0].stock);
    i18n::setLanguage(0);

    const std::string example = R"({"currentStoryPack":"StoryPack_Rizia","variables":"Variable={[\"RiziaDLC.Energy_Modifier_AureusGasField\"]=3,[\"RiziaDLC.Resources_EnergyModifiersTotal\"]=2,[\"RiziaDLC.Resources_Energy\"]=4}"})";
    loadDocumentBytes(example,{},0);
    navigate(4);
    SetWindowTextW(g.search,L"能源");
    check(g.rows.size()==3 && g.rows.front()==riziaResources[2].stock &&
          std::set<std::string>(g.rows.begin(),g.rows.end()).size()==3,
          "A broad search lists the current stock first and keeps each matching modifier once");
    SetWindowTextW(g.search,L"");
    check(std::is_sorted(g.rows.begin(),g.rows.end()),"Clearing a search restores alphabetical browsing");
    findOne(L"能源来源","RiziaDLC.Energy_Modifier_AureusGasField");
    findOne(L"能源净变化",riziaResources[2].turnTotal);
    check(textOf(g.desc).find(L"RiziaDLC.Energy_Modifier_")!=std::wstring::npos,
          "A save with income modifiers displays a searchable prefix");
    check(turnDelta(L"3")==L"+3" && turnDelta(L"-2")==L"-2" && turnDelta(L"0")==L"0" &&
          turnDelta(L"0.00e+9")==L"0.00e+9" && turnDelta(L"1.2e-2")==L"+1.2e-2" &&
          turnDelta(L"")==L"—" && turnDelta(L"—")==L"—", "Signed turn summaries preserve zeros and missing data");
    check(g.doc->render({})==example && pending().empty(), "Resource inspection preserves save bytes and edits");
}

void testPerTurnGuideSearch(const fs::path& path) {
    const auto bytes=readFile(path);
    loadDocumentBytes(bytes,path,0);
    const std::string energy=riziaResources[2].turnTotal;
    const std::string perception="RiziaDLC.Country_GlobalPerception";
    const auto search=[](const wchar_t* query){SetWindowTextW(g.search,query);};
    for(int tab:{0,4}) {
        navigate(tab);
        for(const auto& resource:riziaResources) {
            search(resource.turnUnit);
            check(!g.rows.empty() && g.rows.front()==resource.turnTotal &&
                  std::count(g.rows.begin(),g.rows.end(),resource.turnTotal)==1,
                  "Each Rizia per-turn abbreviation ranks its saved total first exactly once");
        }
        for(const auto& [query,key]:std::initializer_list<std::pair<const wchar_t*,const char*>>{
                {L"+3Apt",riziaResources[1].turnTotal},{L"+1 Bpt",riziaResources[0].turnTotal},
                {L"-4Bpt",riziaResources[0].turnTotal},{L"+2Ept",riziaResources[2].turnTotal},
                {L"\u3000\u221212\u00a0ePt ",riziaResources[2].turnTotal}}) {
            search(query);
            check(g.rows==std::vector<std::string>{key} && g.selected==key &&
                  textOf(g.edit)==wide(g.doc->find(key)->value),
                  "Signed guide amounts locate the total and leave the editor showing the saved value");
        }
        command(FILTER_CHANGED,0);
        check(g.rows.empty(),"A signed resource query respects pending-only filtering");
        command(FILTER_CHANGED,0);
    }
    search(L" ePt ");
    check(g.rows.front()==energy && std::find(g.rows.begin(),g.rows.end(),perception)!=g.rows.end(),
          "Bare EPT keeps the ordinary Perception substring match");
    const auto favorites=g.favorites;
    g.favorites={perception};
    command(FILTER_FAVORITES,0);
    check(g.rows==std::vector<std::string>{perception},"A bare unit still filters its ranked result by favorites");
    search(L"+2EPT");
    check(g.rows.empty(),"A signed unit respects favorites and does not admit unrelated substring results");
    command(FILTER_FAVORITES,0);
    g.favorites=favorites;
    search(L"[\"RiziaDLC.Country_GlobalPerception\"]=3");
    check(g.rows==std::vector<std::string>{perception},"A pasted field assignment containing EPT still selects the raw key");
    for(auto query:{L"3Apt",L"+Apt",L"A-PT",L"+3Apt extra",L"+3Apt+1Bpt",L"+3Aptitude"}) {
        search(query);
        check(std::find(g.rows.begin(),g.rows.end(),riziaResources[1].turnTotal)==g.rows.end(),
              "Malformed or partial unit expressions cannot select the authority total");
    }
    navigate(1);
    search(L"+3Apt");
    check(g.rows.empty(),"The guide shortcut respects the current field category");
    check(pending().empty() && !g.session->canUndo() && g.doc->render({})==bytes,
          "Guide shorthand searches preserve save bytes and history");

    loadDocumentBytes(R"({"currentStoryPack":"StoryPack_Rizia","variables":"Variable={[\"RiziaDLC.Country_GlobalPerception\"]=4}"})",{},0);
    navigate(4);search(L"EPT");
    check(g.rows==std::vector<std::string>{perception},"A missing per-turn value leaves ordinary bare matches available");
    search(L"+2EPT");
    check(g.rows.empty(),"A missing total cannot be manufactured from a signed guide amount");
    loadDocumentBytes(R"({"currentStoryPack":"StoryPack_Main","variables":"Variable={[\"BaseGame.Adaptation\"]=1,[\"RiziaDLC.Resources_AuthorityModifiersTotal\"]=7}"})",{},0);
    navigate(4);search(L"APT");
    check(g.rows==std::vector<std::string>{"BaseGame.Adaptation"},"Rizia unit shortcuts do not apply to a Sordland campaign");
    search(L"+3Apt");
    check(g.rows.empty(),"A signed guide amount does not expose a foreign-campaign total");
}

void testIndustryExpansionSearch(const fs::path& mainFixture) {
    i18n::setLanguage(2);
    const auto bytes=readFile(mainFixture);
    loadDocumentBytes(bytes,mainFixture,0);
    navigate(4);
    const std::string decision="BaseGame.Decision_Turn08_IndustrialExpansion_";
    const std::string policy="BaseGame.Policy_Economy_IndustrialExpansion_";
    struct Sector { const char* decisionSuffix; const char* policySuffix; const wchar_t* name; };
    constexpr Sector sectors[]={
        {"Agricultural","Agricultural",L"agricultural industry"},
        {"Automative","Automotive",L"automotive industry"},
        {"Electronics","Electronics",L"electronics industry"},
        {"Military","Military",L"military industry"}
    };
    for(const auto& sector:sectors) {
        const std::vector<std::string> expected={decision+sector.decisionSuffix,policy+sector.policySuffix};
        SetWindowTextW(g.search,sector.name);
        check(g.rows==expected,"The industry name locates its two saved fields");
        SetWindowTextW(g.search,(std::wstring(L"Expand ")+sector.name).c_str());
        check(g.rows==expected,"The full expansion option locates its decision and policy");
        check(gridCell(0,0)!=gridCell(1,0),"Decision and policy have different list captions");
        for(int row=0;row<2;++row){
            selectRow(expected[row]);
            check(textOf(g.name)==gridCell(row,0) && textOf(g.desc).find(wide(expected[row]))!=std::wstring::npos,
                  "The inspector names the selected row and retains its full save key");
            check(textOf(g.desc).find(tr(L"类型")+L" · "+tr(L"开关"))!=std::wstring::npos,
                  "The advanced details identify the selected decision or policy as a switch");
            if(std::string_view(sector.policySuffix)=="Automotive"){
                SendMessageW(ctl(COPY_KEY),BM_CLICK,0,0);
                MSG click{};
                check(PeekMessageW(&click,g.win,WM_APP+1,WM_APP+1,PM_REMOVE) &&
                      click.wParam==MAKEWPARAM(COPY_KEY,BN_CLICKED) && reinterpret_cast<HWND>(click.lParam)==ctl(COPY_KEY),
                      "The copy button queues its own command for the selected field");
                if(!hostedClipboardAvailable())continue;
                DispatchMessageW(&click);
                check(OpenClipboard(g.win)!=0,"Open the hosted clipboard after using Copy field name");
                const auto data=GetClipboardData(CF_UNICODETEXT);
                const auto copied=data?static_cast<const wchar_t*>(GlobalLock(data)):nullptr;
                const bool correct=copied && wide(expected[row])==copied;
                if(copied)GlobalUnlock(data);
                CloseClipboard();
                check(correct,"The copy button copies the original automotive key including its saved spelling");
            }
        }
    }
    SetWindowTextW(g.search,L"Agricultural");
    check(std::find(g.rows.begin(),g.rows.end(),"BaseGame.Policy_Economy_AgriculturalZone")!=g.rows.end(),
          "Searching for agriculture alone still includes the agricultural zone");
    SetWindowTextW(g.search,L"industry AGRICULTURAL policy");
    check(g.rows==std::vector<std::string>{policy+"Agricultural"},"A policy qualifier narrows the industry search");
    SetWindowTextW(g.search,L"Agricultural Industry Military");
    check(g.rows.empty(),"An unrelated industry choice does not match agricultural expansion");
    SetWindowTextW(g.search,L"Automative");
    check(g.rows==std::vector<std::string>{decision+"Automative"} && textOf(g.name)==L"Auto decision",
          "The original decision key spelling finds the short English caption");
    SetWindowTextW(g.search,L"[\"BaseGame.Policy_Economy_IndustrialExpansion_Automotive\"]=true");
    check(g.rows==std::vector<std::string>{policy+"Automotive"} && pending().empty() && !g.session->canUndo() &&
          g.doc->render({})==bytes,"An exact assignment locates the policy without staging a change");

    for(int language:{0,1}){
        i18n::setLanguage(language);
        g.captions.clear();
        const auto oldName=advancedZhLabel(policy+"Automotive");
        SetWindowTextW(g.search,(language==1?i18n::traditional(oldName):oldName).c_str());
        check(g.rows==std::vector<std::string>{policy+"Automotive"} && textOf(g.name)==tr(L"汽车扩张政策"),
              "The former Chinese caption finds the short policy title in either writing system");
    }
    const std::string partial=R"({"currentStoryPack":"StoryPack_Main","variables":"Variable={)"
        R"([\"BaseGame.Decision_Turn08_IndustrialExpansion_Military\"]=true,)"
        R"([\"BaseGame.Decision_Turn08_IndustrialExpansion_MilitaryBonus\"]=false,)"
        R"([\"BaseGame.ExpandMilitaryIndustryFund\"]=2}"})";
    loadDocumentBytes(partial,{},0);
    navigate(4);
    SetWindowTextW(g.search,L"expand military industry");
    check(g.rows==std::vector<std::string>{decision+"Military","BaseGame.ExpandMilitaryIndustryFund"},
          "A partial save retains a literal match and excludes the missing policy and lookalike decision");
    i18n::setLanguage(0);
}

void testEpaGuideSearch(const fs::path& mainFixture) {
    i18n::setLanguage(0);
    const auto bytes=readFile(mainFixture);
    loadDocumentBytes(bytes,mainFixture,0);
    navigate(4);
    const auto search=[](const wchar_t* query){SetWindowTextW(g.search,query);};
    const std::string policy="BaseGame.Policy_Economy_EnergyProtectionAct_";
    const std::string turn="BaseGame.Turn03_Admin_EnergyProtectionAct_";
    const std::string promise="BaseGame.Relations_Ewald_PromiseNotHarsherEPA";
    const std::vector<std::string> family={policy+"10Percent",policy+"49Percent",policy+"Default",policy+"Removed",
                                          turn+"10Percent",turn+"49Percent",turn+"Keep20Percent",turn+"Removed"};
    const auto hasFamily=[&]{
        return std::any_of(family.begin(),family.end(),[](const auto& key){
            return std::find(g.rows.begin(),g.rows.end(),key)!=g.rows.end();
        });
    };
    search(L" ePa ");
    check(g.rows.size()>=family.size() && std::equal(family.begin(),family.end(),g.rows.begin()) &&
          std::set<std::string>(g.rows.begin(),g.rows.end()).size()==g.rows.size(),
          "EPA ranks each saved policy and turn field once before ordinary matches");
    check(std::find(g.rows.begin(),g.rows.end(),promise)!=g.rows.end() &&
          std::find(g.rows.begin(),g.rows.end(),"BaseGame.Enable_Preparations")!=g.rows.end(),
          "EPA preserves the promise key and existing substring matches");
    for(const auto& [query,expected]:std::vector<std::pair<const wchar_t*,std::vector<std::string>>>{
            {L"EPA 10",{policy+"10Percent",turn+"10Percent"}},{L"EPA 10%",{policy+"10Percent",turn+"10Percent"}},
            {L"EPA 49%",{policy+"49Percent",turn+"49Percent"}},{L"49\uFF05\u3000epa",{policy+"49Percent",turn+"49Percent"}},
            {L"20% EPA",{turn+"Keep20Percent"}},{L"EPA default",{policy+"Default"}},
            {L"EPA repeal",{policy+"Removed",turn+"Removed"}},{L"EPA removed",{policy+"Removed",turn+"Removed"}}}) {
        search(query);
        check(g.rows==expected,"Qualified EPA searches match only the corresponding saved choices");
    }
    for(const auto query:{L"EPA 9%",L"EPA 3",L"EPA 100%",L"EPA 49% repeal",L"Episode",L"Energy EPAx"}) {
        search(query);
        check(!hasFamily(),"Partial percentages, turn numbers, conflicting choices and longer tokens do not gain an EPA alias");
    }
    search(L"EnergyProtectionAct");
    check(g.rows==family,"The full saved field family is still searchable in normal order");
    search(L"[\"BaseGame.Turn03_Admin_EnergyProtectionAct_49Percent\"]=true");
    check(g.rows==std::vector<std::string>{turn+"49Percent"},"Pasting a single EPA assignment still selects its exact key");
    const auto oldFavorites=g.favorites;
    g.favorites={promise,policy+"49Percent"};
    search(L"EPA");
    command(FILTER_FAVORITES,0);
    check(g.rows==std::vector<std::string>{policy+"49Percent",promise},"EPA favorites include the ranked field and the literal result");
    command(FILTER_FAVORITES,0);
    g.favorites=oldFavorites;
    command(FILTER_CHANGED,0);
    check(g.rows.empty(),"EPA respects the pending-only view");
    command(FILTER_CHANGED,0);
    navigate(0);search(L"EPA");
    check(!hasFamily(),"EPA does not expose advanced policies on the resources tab");
    check(pending().empty() && !g.session->canUndo() && g.doc->render({})==bytes,"EPA searches preserve source bytes and edit history");

    const std::string variables=R"(","variables":"Variable={[\"BaseGame.Policy_Economy_EnergyProtectionAct_Removed\"]=true,[\"BaseGame.Relations_Ewald_PromiseNotHarsherEPA\"]=false,[\"RiziaDLC.Pales_Rizia_PreparationsUnification\"]=false}"})";
    for(const bool sordland:{true,false}) {
        const auto story=sordland?"StoryPack_Main":"StoryPack_Rizia";
        loadDocumentBytes(std::string(R"({"currentStoryPack":")")+story+variables,{},0);
        navigate(4);search(L"EPA");
        const std::vector<std::string> expected=sordland?std::vector<std::string>{policy+"Removed",promise}:
                                                 std::vector<std::string>{"RiziaDLC.Pales_Rizia_PreparationsUnification"};
        check(g.rows==expected,"Aliases only rank fields present in Sordland, retaining raw matches in mixed campaign data");
        search(L"EPA 49%");
        check(g.rows.empty(),"Missing EPA fields cannot be created by a percentage query");
    }
}

void testPublicOpinionSearch() {
    i18n::setLanguage(0);
    for (const bool sordland : {true, false}) {
        const auto story = sordland ? "StoryPack_Main" : "StoryPack_Rizia";
        const std::string key = sordland ? "BaseGame.Public_Opinion" : "RiziaDLC.Country_PublicOpinion";
        const std::string bytes = std::string(R"({"currentStoryPack":")") + story +
            R"(","variables":"Variable={[\"BaseGame.Public_Opinion\"]=9,[\"BaseGame.Bludish_Opinion\"]=17,)"
            R"([\"RiziaDLC.Country_PublicOpinion\"]=8,[\"RiziaDLC.Country_DastnuristOpinion\"]=12,)"
            R"([\"RiziaDLC.Resources_Military_Manpower\"]=4,[\"RiziaDLC.Decision_Floating_DastnuristApproval_Happened\"]=true}"})";
        loadDocumentBytes(bytes, {}, 0);
        for (const int tab : {sordland ? 1 : 2, 4}) {
            navigate(tab);
            for (const auto query : {L"民意",L"支持率",L"民调",L"民調",L"public approval",L"公众支持度",L"public opinion"}) {
                SetWindowTextW(g.search, query);
                check(g.rows == std::vector<std::string>{key} && g.selected == key,
                      "Public opinion terms select the active campaign's overall score");
                check(textOf(g.name) == L"公众支持度" && textOf(g.desc).find(L"不是百分比") != std::wstring::npos,
                      "Polling aliases preserve the score label and its units");
            }
            SetWindowTextW(g.search, wide(key).c_str());
            check(g.rows == std::vector<std::string>{key}, "The raw public opinion key remains searchable");
            SetWindowTextW(g.search, L" pO ");
            check(!g.rows.empty() && g.rows.front() == key && std::count(g.rows.begin(),g.rows.end(),key) == 1,
                  "The PO abbreviation shows the active campaign score first, once");
        }
        if (!sordland) {
            const std::string manpower = "RiziaDLC.Resources_Military_Manpower";
            check(g.rows == std::vector<std::string>{key,manpower}, "PO keeps unrelated substring results available");
            selectRow(manpower);
            refresh();
            check(g.selected == manpower, "A player's chosen substring result keeps its selection");
            command(FILTER_CHANGED,0);
            check(g.rows.empty(), "The PO shortcut respects pending-only filtering");
            command(FILTER_CHANGED,0);
            const auto oldFavorites = g.favorites;
            g.favorites = {manpower};
            command(FILTER_FAVORITES,0);
            check(g.rows == std::vector<std::string>{manpower}, "The PO shortcut respects favorites-only filtering");
            command(FILTER_FAVORITES,0);
            g.favorites = oldFavorites;
            SetWindowTextW(g.search, L"P-O");
            check(g.rows.front() == manpower, "Only a complete PO query changes the normal substring order");
        }
        check(g.doc->render({}) == bytes && pending().empty(), "Searching opinion scores leaves the save unchanged");
    }
    loadDocumentBytes(R"({"currentStoryPack":"StoryPack_Rizia","variables":"Variable={[\"RiziaDLC.Resources_Military_Manpower\"]=4}"})",{},0);
    navigate(4);
    SetWindowTextW(g.search,L"PO");
    check(g.rows == std::vector<std::string>{"RiziaDLC.Resources_Military_Manpower"},
          "Without a public opinion field, PO still shows ordinary matches");
}

void testReviewCsv(const fs::path& riziaPath,const fs::path& mainPath){
    const auto riziaBytes=readFile(riziaPath);
    loadDocumentBytes(riziaBytes,riziaPath,0);
    const auto path=fs::temp_directory_path()/(L"suzerain-review-"+writeId()+L".csv");
    auto exportCsv=[&]{
        const auto staged=pending();
        const bool undo=g.session->canUndo(),redo=g.session->canRedo();
        writeFieldCsv(path);
        const auto bytes=readFile(path);
        fs::remove(path);
        check(pending()==staged&&g.session->canUndo()==undo&&g.session->canRedo()==redo,
              "Export preserves staged fields and undo/redo availability");
        return bytes;
    };
    auto expectCsv=[&](const rizia::ChangeMap& expected,const char* reason){
        const auto csv=exportCsv();
        check(csv==renderFieldCsv(*g.doc,expected),reason);
    };

    g.autoCap=true;
    const auto unchanged=exportCsv();
    preset(99);
    auto linked=pending();
    for(const auto& resource:riziaResources)linked[resource.cap]="99";
    expectCsv(linked,"CSV includes all three original cap values and their linked current values");
    check(g.session->undo()&&pending().empty(),"One undo removes the stock preset after export");
    check(exportCsv()==unchanged,"Undo removes derived values from the exported CSV");
    check(g.session->redo(),"Export keeps the original preset available for redo");

    const auto budgetCap=riziaResources[0].cap;
    g.session->applyBatch({{budgetCap,"120"}});
    linked[budgetCap]="120";
    expectCsv(linked,"A sufficient manual cap overrides automatic synchronization in the CSV");
    g.session->applyBatch({{budgetCap,"60"}});
    expectCsv(pending(),"A conflicting manual cap exports only explicit changes");
    g.session->revertField(budgetCap);
    g.autoCap=false;
    expectCsv(pending(),"Disabled synchronization exports only explicit stock edits");
    g.autoCap=true;
    check(readFile(riziaPath)==riziaBytes,"Export keeps the Rizia save byte-for-byte intact");

    const auto mainBytes=readFile(mainPath);
    loadDocumentBytes(mainBytes,mainPath,0);
    const auto mainCsv=exportCsv();
    check(mainCsv==renderFieldCsv(*g.doc,{})&&mainCsv.find("RiziaDLC.")==std::string::npos,
          "Rizia linked values do not leak into a new Sordland session");
    check(readFile(mainPath)==mainBytes,"Export keeps the Sordland save byte-for-byte intact");

    const std::string customKey=u8"BaseGame.汉字Mod🦊,\"Q\"";
    const std::string customSave=u8R"({"currentStoryPack":"StoryPack_Main","variables":"Variable={['BaseGame.汉字Mod🦊,\"Q\"']=false}"})";
    const int originalLanguage=i18n::language;
    for(int language:{0,1}){
        i18n::setLanguage(language);
        loadDocumentBytes(customSave,{},0);
        navigate(4);
        SetWindowTextW(g.search,L"汉字Mod🦊");
        check(g.rows==std::vector<std::string>{customKey},"The original Unicode field name is searchable in both Chinese interfaces");
        SetWindowTextW(g.search,LR"(['BaseGame.汉字Mod🦊,"Q"']=true)");
        check(g.rows==std::vector<std::string>{customKey} && pending().empty(),
              "Pasted custom keys preserve Unicode and quoted punctuation without applying their value");
        SetWindowTextW(g.search,LR"([\"BaseGame.汉字Mod🦊)");
        check(g.rows==std::vector<std::string>{customKey},"An escaped guide prefix can contain multiple scripts");
        g.session->applyBatch({{customKey,"true"}});
        const std::string prefix=u8"\"StoryPack_Main\",\"BaseGame.汉字Mod🦊,\"\"Q\"\"\",\"";
        const std::string caption=language==0?u8"汉字Mod🦊":u8"漢字Mod🦊";
        check(exportCsv().find(prefix+caption+",\"\"Q\"\"\",\"false\",\"true\",\"boolean\"\r\n")!=std::string::npos,
              "Chinese field CSV preserves Unicode keys, localized labels, quotes and boolean edits");
    }
    i18n::setLanguage(originalLanguage);
}

void testPatchImport(const fs::path& sample){
    const auto original=readFile(sample);
    loadDocumentBytes(original,sample,0);
    navigate(4);
    const std::string header="# SuzerainPatch 1 StoryPack_Main\n";
    const std::string budget="BaseGame.GovernmentBudget",wealth="BaseGame.PersonalWealth";
    SetWindowTextW(g.search,L"GB");
    selectRow(budget);SetFocus(ctl(PATCH_IMPORT));
    for(const auto& patch:{header,header+budget+"=10"}){
        importPatch(patch);
        check(g.tab==4 && g.selected==budget && textOf(g.search)==L"GB" &&
              GetFocus()==ctl(PATCH_IMPORT) && g.noticeText==L"方案未改变当前数值",
              "An unchanged or header-only patch preserves the field, filter and keyboard focus");
        check(pending().empty() && !g.session->canUndo(),"An unchanged patch creates no history");
    }

    importPatch(header+wealth+"=9");
    check(g.tab==5 && g.review.size()==1 && g.review.at(wealth)=="9" && GetFocus()==g.grid &&
          g.noticeText==L"方案已导入，待保存","An effective import opens the populated review");
    navigate(4);
    importPatch(header+wealth+"=9");
    check(g.tab==4 && pending().at(wealth)=="9" && g.noticeText==L"方案未改变当前数值",
          "Reapplying a staged value keeps existing edits and the Advanced page");
    importPatch(header+wealth+"=5");
    check(g.tab==5 && pending().empty() && g.review.empty() && !IsWindowEnabled(ctl(CONFIRM_SAVE)) &&
          g.noticeText==L"已恢复原值，无需保存","Restoring the last staged field reports the saved values");
    command(HISTORY_UNDO,0);
    check(pending().at(wealth)=="9" && g.session->canRedo(),"Restoring saved values remains undoable");
    navigate(4);SetFocus(ctl(PATCH_IMPORT));
    SetWindowTextW(g.edit,L"13");
    importPatch(header+budget+"=13");
    check(g.editingDirty && textOf(g.edit)==L"13" && !pending().count(budget) && g.session->canRedo() &&
          g.tab==4 && GetFocus()==ctl(PATCH_IMPORT),"A patch matching the typed draft preserves it and the redo branch");
    for(const auto& invalid:{header+"bad assignment",header+budget+"=17\nBaseGame.Missing=1"}){
        bool rejected=false;
        try{importPatch(invalid);}catch(const std::exception&){rejected=true;}
        check(rejected && g.editingDirty && textOf(g.edit)==L"13" && !pending().count(budget) &&
              pending().size()==1 && g.session->canRedo() && g.tab==4,
              "A malformed or partially valid patch leaves the draft, staged values and history intact");
    }
    importPatch(header+budget+"=17");
    check(g.tab==5 && !g.editingDirty && g.review.at(budget)=="17" && g.review.at(wealth)=="9",
          "The patch wins over a typed draft while preserving other staged fields");
    command(HISTORY_UNDO,0);
    check(pending().at(budget)=="13","Undoing the import restores the separately staged input");
    command(HISTORY_UNDO,0);
    check(!pending().count(budget) && pending().at(wealth)=="9" && readFile(sample)==original,
          "Undoing the input restores the previous edit set without writing the save");
}

void testReviewShortcut(const fs::path& sample) {
    const auto source=readFile(sample);
    loadDocumentBytes(source,sample,0);
    navigate(0);
    SetFocus(g.search);
    check(handleEditorShortcut('S',GetFocus()) && g.tab==5 && g.rows.empty() &&
          GetFocus()==ctl(NAV_BASE+5),"An empty review focuses its navigation button");

    navigate(0);
    const std::string budget="BaseGame.GovernmentBudget";
    selectRow(budget);
    SetFocus(g.edit);
    SetWindowTextW(g.edit,L"invalid");
    const auto timer=SetTimer(nullptr,0,50,dismissValidationWarning);
    check(timer!=0,"Install warning handler for review validation");
    handleEditorShortcut('S',GetFocus());
    KillTimer(nullptr,timer);
    check(g.tab==0 && GetFocus()==g.edit && textOf(g.edit)==L"invalid" && g.editingDirty &&
          pending().empty(),"An invalid value stays in its editor when review is requested");

    g.session->applyBatch({{"BaseGame.PersonalWealth","12"}});
    SetWindowTextW(g.edit,L"31");
    check(handleEditorShortcut('S',GetFocus()) && g.tab==5 && GetFocus()==g.grid &&
          g.rows.size()==2 && g.review.at(budget)=="31","Ctrl+S stages the draft and focuses the review rows");
    const auto selected=g.selected;
    const auto edits=pending();
    SendMessageW(GetFocus(),WM_KEYDOWN,selected==g.rows.front()?VK_DOWN:VK_UP,1);
    check(g.selected!=selected && GetFocus()==g.grid && pending()==edits && readFile(sample)==source,
          "An arrow immediately inspects the other change without altering the save or pending values");
    SetFocus(ctl(UNDOALL));
    command(UNDOALL,BN_CLICKED);
    check(g.rows.empty() && GetFocus()==ctl(HISTORY_UNDO) && IsWindowEnabled(ctl(HISTORY_UNDO)),
          "Clearing all changes focuses the available undo action");
    command(HISTORY_UNDO,BN_CLICKED);
    check(GetFocus()==g.grid && g.rows.size()==2 && pending()==edits,
          "Undoing Clear All returns the restored changes to keyboard inspection");
    const auto restored=g.selected;
    SendMessageW(g.grid,WM_KEYDOWN,restored==g.rows.front()?VK_DOWN:VK_UP,1);
    check(g.selected!=restored && pending()==edits,"Arrow keys immediately move between restored changes");
    SetFocus(ctl(REVIEW_REVERT));
    command(REVIEW_REVERT,BN_CLICKED);
    check(g.rows.size()==1 && g.selected==g.rows.front() && GetFocus()==g.grid &&
          ListView_GetNextItem(g.grid,-1,LVNI_FOCUSED|LVNI_SELECTED)==0,
          "Reverting one of two changes focuses the remaining selected row");
    SetFocus(ctl(REVIEW_REVERT));
    command(REVIEW_REVERT,BN_CLICKED);
    check(g.review.empty() && GetFocus()==ctl(HISTORY_UNDO) && IsWindowEnabled(ctl(HISTORY_UNDO)),
          "Reverting the last change focuses Undo");
    command(HISTORY_UNDO,BN_CLICKED);
    check(g.rows.size()==1 && g.selected==g.rows.front() && GetFocus()==g.grid,
          "Undo restores the last reverted change and focuses its row");

    loadDocumentBytes(source,sample,0);
    g.session->applyBatch({{budget,"31"}});
    navigate(5);
    check(handleEditorShortcut('Z',GetFocus()) && g.rows.empty() && !IsWindowEnabled(ctl(HISTORY_UNDO)) &&
          GetFocus()==ctl(HISTORY_REDO),"Undoing the only staged edit from the grid makes Redo keyboard-ready");
    command(HISTORY_REDO,BN_CLICKED);
    check(g.selected==budget && GetFocus()==g.grid && g.review.at(budget)=="31",
          "Redoing the only edit from its action restores keyboard inspection");
    SetFocus(ctl(NAV_BASE+5));
    check(handleEditorShortcut('Z',GetFocus()) && g.rows.empty() && GetFocus()==ctl(NAV_BASE+5) &&
          readFile(sample)==source,"History commands preserve other available keyboard focus and leave the save intact");
}

void testReview(const fs::path& path){
    loadDocumentBytes(readFile(path),path,0);
    const std::string stock="RiziaDLC.Resources_Budget";
    const std::string cap="RiziaDLC.Rizia_HUDStat_Budget_Max";
    preset(99);
    check(pending().size()==3&&!pending().count(cap),"Resource preset stages stock only");
    check(textOf(ctl(NAV_BASE+5))==L"修改预览  6","Editing-page count includes all automatic cap rows");
    navigate(5);
    check(g.review.size()==6,"Review includes all derived caps");
    check(textOf(ctl(NAV_BASE+5))==L"修改预览  6","Review navigation count matches its actual row count");
    selectRow(cap);
    check(reviewRevertKey()==stock,"Derived cap identifies its stock source");
    check(textOf(ctl(REVIEW_REVERT))==L"撤回关联库存","Derived row identifies the linked action");
    command(REVIEW_REVERT,0);
    check(!g.review.count(cap)&&!g.review.count(stock)&&g.review.size()==4,"Linked reversion affects only one resource");
    check(textOf(ctl(NAV_BASE+5))==L"修改预览  4","Navigation count updates after linked reversion");
    command(HISTORY_UNDO,0);
    check(g.review.size()==6&&g.review.count(cap),"Undo restores the linked pair");
    command(HISTORY_REDO,0);
    check(g.review.size()==4&&!g.review.count(stock),"Redo reapplies the reversion");
    selectRow("RiziaDLC.Resources_Energy");
    command(REVIEW_REVERT,0);
    check(g.review.size()==2,"Explicit stock reversion recalculates the preview");

    g.session->reset();
    g.autoCap=false;
    preset(99);navigate(5);
    check(g.review.size()==3&&!g.reviewError.empty(),"Disabled cap sync leaves the explicit stock edits reviewable");
    check(!IsWindowEnabled(ctl(CONFIRM_SAVE))&&!IsWindowEnabled(ctl(SAVEAS)),"Invalid review disables both write actions");
    for(int i=0;i<3;++i)command(REVIEW_REVERT,0);
    check(g.rows.empty()&&g.reviewError.empty()&&pending().empty()&&!IsWindowEnabled(ctl(REVIEW_REVERT)),"Every conflicting edit can be removed in review");
    g.autoCap=true;
    g.session->applyBatch({{stock,"99"},{cap,"60"}});
    navigate(5);
    check(!g.reviewError.empty()&&!IsWindowEnabled(ctl(CONFIRM_SAVE)),"Explicit insufficient caps are reported");
    selectRow(cap);command(REVIEW_REVERT,0);
    check(g.reviewError.empty()&&g.review.at(cap)=="99"&&IsWindowEnabled(ctl(CONFIRM_SAVE)),
          "Removing an explicit cap override restores normal automatic adjustment");
    selectRow(cap);
    SetFocus(ctl(REVIEW_REVERT));
    command(REVIEW_REVERT,BN_CLICKED);
    check(g.rows.empty() && pending().empty() && GetFocus()==ctl(HISTORY_UNDO),
          "Reverting the last linked resource and automatic cap focuses Undo");
    command(HISTORY_UNDO,BN_CLICKED);
    check(g.rows.size()==2 && g.review.count(stock) && g.review.count(cap) && GetFocus()==g.grid,
          "Undoing the linked reversion restores both review rows to keyboard inspection");
}
}

int main(int argc,char** argv){
    if(argc!=3)return 2;
    try{
        Gdiplus::GdiplusStartupInput graphicsInput;
        ULONG_PTR token{};
        check(Gdiplus::GdiplusStartup(&token,&graphicsInput,nullptr)==Gdiplus::Ok,"Initialize GDI+ for native editor painting");
        struct GraphicsShutdown { ULONG_PTR token; ~GraphicsShutdown(){Gdiplus::GdiplusShutdown(token);} } graphics{token};
        testInterfaceIcons();
        INITCOMMONCONTROLSEX controls{sizeof(controls),ICC_WIN95_CLASSES};
        InitCommonControlsEx(&controls);
        g.bg=CreateSolidBrush(Theme::bg);g.panel=CreateSolidBrush(Theme::panel);g.input=CreateSolidBrush(Theme::input);
        fonts();
        WNDCLASSW wc{};wc.lpfnWndProc=windowProc;wc.hInstance=GetModuleHandleW(nullptr);wc.lpszClassName=L"SuzerainEditorRegression";
        check(RegisterClassW(&wc)!=0,"Register test editor");
        const HWND window=CreateWindowW(wc.lpszClassName,L"",WS_OVERLAPPEDWINDOW,0,0,1120,740,nullptr,nullptr,wc.hInstance,nullptr);
        check(window!=nullptr&&g.grid,"Create hidden editor");
        testRailMotion();
        testChoiceHintsPreference();
        testBackupRefreshAndRestore(fs::u8path(argv[1]));
        testBackupSaveAs();
        testReloadView();
        testResourceCards();
        testWorkspaceComparison();
        testVirtualWorkspace();
        testNeutralLens();
        testNeutralLensPatch2();
        testSaveQueries();
        testPickerSearchWhileScanning(fs::u8path(argv[1]));
        testPickerCurrentSave(fs::u8path(argv[1]));
        testPickerFilterSelection(fs::u8path(argv[1]),fs::u8path(argv[2]));
        testSearchControls(fs::u8path(argv[1]));
        testGuideKeyboard();
        testFieldDetailKeyboard(fs::u8path(argv[1]));
        testFieldActivation(fs::u8path(argv[1]));
        testHistoryShortcuts(fs::u8path(argv[1]));
        testDraftMatchesEffectiveValue(fs::u8path(argv[1]));
        testPendingFilterOnRowChange(fs::u8path(argv[1]));
        testSearch(fs::u8path(argv[1]));
        testExactFieldSearch(fs::u8path(argv[1]).parent_path());
        testSordlandGuideSearch(fs::u8path(argv[1]));
        testPortugueseFieldSearch(fs::u8path(argv[1]),fs::u8path(argv[2]));
        testGuidePrefixSearch(fs::u8path(argv[2]));
        testResourceSearch(fs::u8path(argv[2]));
        testPerTurnGuideSearch(fs::u8path(argv[2]));
        testIndustryExpansionSearch(fs::u8path(argv[1]).parent_path()/"fixture_all_main.json");
        testEpaGuideSearch(fs::u8path(argv[1]).parent_path()/"fixture_all_main.json");
        testPublicOpinionSearch();
        testPatchImport(fs::u8path(argv[1]));
        testReviewShortcut(fs::u8path(argv[1]));
        testReview(fs::u8path(argv[2]));
        testReviewCsv(fs::u8path(argv[2]),fs::u8path(argv[1]));
        testAppearance(fs::u8path(argv[1]));
        testFavorites(fs::u8path(argv[1]),fs::u8path(argv[2]));
        testInspectorLayout(fs::u8path(argv[2]));
        testChineseFonts(fs::u8path(argv[1]));
        testTypography(fs::u8path(argv[2]));
        testSponsorDialog();
        DestroyWindow(window);
        std::cout<<"PASS: "<<checks<<" native editor checks\n";
        return 0;
    }catch(const std::exception& error){
        std::cerr<<"FAIL after "<<checks<<" checks: "<<error.what()<<'\n';
        return 1;
    }
}
