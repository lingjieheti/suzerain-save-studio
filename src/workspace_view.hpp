#pragma once

int navStart(const WorkspaceGeometry& a) { return a.compactRail ? 65 : (a.shortScreen ? 87 : 138); }
int navStep(const WorkspaceGeometry& a) { return a.shortScreen ? 33 : a.height<640 ? 39 : 43; }
int navGap(const WorkspaceGeometry& a) { return a.shortScreen || a.compactRail ? 12 : 30; }
int navY(const WorkspaceGeometry& a, int index) {
    return navStart(a) + index * navStep(a) + (index >= 5 ? navGap(a) : 0);
}
bool compactFieldTools(const WorkspaceGeometry& a) { return a.list < (g.tab==4 ? 560 : 450); }
int pendingFilterWidth() {
    const auto text=tr(L"只看待保存");
    auto dc=GetDC(g.win);auto old=SelectObject(dc,g.font);
    SIZE extent{};GetTextExtentPoint32W(dc,text.c_str(),static_cast<int>(text.size()),&extent);
    SelectObject(dc,old);ReleaseDC(g.win,dc);
    return 33+MulDiv(extent.cx,96,g.dpi);
}
int searchWidth(const WorkspaceGeometry& a) {
    if(stackAdvancedFilters(a))return a.list;
    bool compact=compactFieldTools(a);
    return a.list - pendingFilterWidth() - 6 - (g.tab==4 ? (compact ? 153 : 213) : 0);
}
int inspectorPad(const WorkspaceGeometry& a) { return a.inspector < 218 ? 9 : 18; }
int valueLabelHeight(const WorkspaceGeometry& a){
    const auto caption=textOf(g.valueLabel);
    RECT bounds{0,0,px(a.inspector-2*inspectorPad(a)),0};
    auto dc=GetDC(g.valueLabel);
    auto old=SelectObject(dc,g.small);
    DrawTextW(dc,caption.c_str(),static_cast<int>(caption.size()),&bounds,DT_CALCRECT|DT_WORDBREAK|DT_NOPREFIX);
    SelectObject(dc,old);ReleaseDC(g.valueLabel,dc);
    return std::max(20,static_cast<int>((bounds.bottom*96+g.dpi-1)/g.dpi));
}

int fieldTitleHeight(const WorkspaceGeometry& a) {
    const int minimum=a.shortScreen?25:34;
    const int width=a.inspector-2*inspectorPad(a);
    RECT text{0,0,px(width),0};
    const auto title=textOf(g.name);
    auto dc=GetDC(g.name);
    auto old=SelectObject(dc,g.bold);
    DrawTextW(dc,title.c_str(),static_cast<int>(title.size()),&text,DT_CALCRECT|DT_WORDBREAK|DT_NOPREFIX|DT_EXPANDTABS);
    SelectObject(dc,old);ReleaseDC(g.name,dc);
    const int needed=(text.bottom*96+g.dpi-1)/g.dpi;
    // Reserve the original-value row, input, actions and a readable strip
    // of scrollable notes. Very long raw field names also have a tooltip.
    const int below=3+(a.shortScreen?27:34)+valueLabelHeight(a)+42+(a.shortScreen?40:47)+(g.tab==4?37:0)+(a.shortScreen?0:9);
    const int room=a.bottom-a.inspectorY()-(a.shortScreen?12:19)-below-(a.shortScreen?10:16)-32-
                   (a.comparison()?93:0);
    return std::clamp(needed,minimum,std::max(minimum,room));
}

void layout() {
    if (!g.grid) return;
    auto a = workspaceGeometry();
    bool edit = g.tab < 5, review = g.tab == 5, backup = g.tab == 6, help = g.tab == 7;
    g.gridTop = a.listY; g.tableW = a.list; g.rightX = a.right;
    const int toolbarEnd = a.left + a.content;
    const bool showComparison=a.comparison() && (edit || review) && !g.rows.empty();
    const bool noResults=a.emptyFilter();
    const int toolsWidth = fileToolbarWidth(a);
    const auto widths = fileActionWidths(toolsWidth);
    int tx = toolbarEnd - toolsWidth;
    constexpr int fileActions[]={RELOAD,FOLDER,OPEN,LATEST};
    for (size_t i=0;i<widths.size();++i) {
        place(ctl(fileActions[i]), tx, a.shortScreen ? 7 : 18, widths[i], 32);
        tx += widths[i] + fileActionGap(fileActions[i]);
    }
    const int themeWidth=a.compactRail?116:g.appearanceWidth;
    const auto rail=navigationRail(a);
    if(a.dockAppearance){
        place(ctl(APPEARANCE),rail.controlsLeft()+3,a.height-113,rail.controlsWidth()-6,30);
        const int available=a.content*49/100;
        place(g.meta,a.left,57,available,22);
        place(g.path,a.left+available+26,57,a.content-available-26,22);
    }else{
        const int themeRight=toolbarEnd-(a.compactRail?121:0);
        place(ctl(APPEARANCE),themeRight-themeWidth,a.shortScreen?44:55,themeWidth,29);
        const int pathWidth=themeRight-themeWidth-a.left-8;
        place(g.meta, a.left, a.shortScreen ? 39 : 49, pathWidth, 20);
        place(g.path, a.left+18, a.shortScreen ? 57 : 71, pathWidth-18, 19);
    }
    if (a.compactRail) place(ctl(LANGUAGE), toolbarEnd-116, a.shortScreen ? 43 : 57,116,300);
    else place(ctl(LANGUAGE),rail.controlsLeft()+3,a.height-(a.shortScreen?39:73),rail.controlsWidth()-6,300);
    for (int i=0;i<8;++i) place(ctl(NAV_BASE+i),rail.controlsLeft(),navY(a,i),rail.controlsWidth(),navStep(a)-4);
    const int supportY=a.height-(a.compactRail?42:a.shortScreen?73:a.dockAppearance?153:108);
    place(ctl(SUPPORT_AUTHOR),rail.controlsLeft(),supportY,rail.controlsWidth(),30);

    for(int i=0;i<3;++i){
        const int inset=a.splitResources?6:0;
        const int gap=a.splitResources?5:a.content<700?7:12;
        const int width=a.resourceWidth()-2*inset;
        const int start=i*(width+gap)/3, end=(i+1)*(width+gap)/3-gap;
        if(a.metricHeight)place(ctl(RESOURCE_FIRST+i),a.left+start+inset,a.headerBottom+inset,end-start,a.metricHeight);
        visible(RESOURCE_FIRST+i,a.metricHeight>0);
    }
    const int presetInset=a.splitResources?12:0;
    const int presetRight=a.left+a.resourceWidth()-presetInset;
    const int presetW = a.resourceWidth() < 610 ? 114 : 138;
    const int presetY=a.presetsY+(a.splitResources?1:0);
    place(ctl(PRESET99),presetRight-2*presetW-7,presetY,presetW,31);
    place(ctl(PRESET999),presetRight-presetW,presetY,presetW,31);
    place(ctl(AUTOCAP),a.left+presetInset,presetY,std::min(270,a.resourceWidth()-2*(presetW+presetInset)-14),31);
    int sw = searchWidth(a);
    const bool showClear=edit && GetWindowTextLengthW(g.search)>0;
    place(g.search, a.left+33, a.toolsY+5, sw-46-(showClear?24:0), 22);
    place(ctl(CLEAR_FIELD_SEARCH),a.left+sw-34,a.toolsY+4,24,24);
    visible(CLEAR_FIELD_SEARCH,showClear);
    bool compactTools=compactFieldTools(a), stacked=stackAdvancedFilters(a);
    int filtersY=a.toolsY+(stacked?37:0);
    int changedW=stacked?std::max(a.list*40/100,pendingFilterWidth()):pendingFilterWidth();
    int favoritesW=stacked?a.list*26/100:compactTools?70:100;
    int patchW=stacked?a.list-changedW-favoritesW-10:compactTools?74:104;
    int filtersX=stacked?a.left:a.left+sw+5;
    place(ctl(FILTER_CHANGED),filtersX,filtersY,changedW,32);
    place(ctl(FILTER_FAVORITES),filtersX+changedW+5,filtersY,favoritesW,32);
    place(ctl(PATCH_IMPORT),a.right-a.gap-patchW,filtersY,patchW,32);
    place(ctl(BACKUP_REFRESH), a.left, a.toolsY, 96, 32);
    place(ctl(BACKUP_FOLDER), a.left+102, a.toolsY, std::min(165,a.list-102), 32);
    const int guideX=a.left+guideSegmentInset, guideY=a.toolsY+guideSegmentInset;
    place(ctl(HELP_USAGE), guideX, guideY, guideSegmentWidth, 32-2*guideSegmentInset);
    place(ctl(HELP_LICENSES), guideX+guideSegmentWidth+guideSegmentGap, guideY, guideSegmentWidth, 32-2*guideSegmentInset);
    int listY = review ? a.toolsY : a.listY;
    const int gridInset=a.compactRail?4:7;
    place(g.grid,a.left+gridInset,listY+gridInset,a.gridWidth()-2*gridInset,a.bottom-listY-2*gridInset);
    const int center=listY+(a.bottom-listY+30)/2;
    const int emptyY=std::max(listY+36,center-(noResults?35:14));
    const bool hint=noResults && g.tab==4 && g.favoritesOnly && !g.changedOnly && g.pages[4].query.empty();
    const int hintHeight=hint?48:26;
    place(g.empty,a.left+12,emptyY,a.gridWidth()-24,hintHeight);
    place(ctl(CLEAR_FILTERS),a.left+(a.gridWidth()-168)/2,emptyY+hintHeight+8,168,32);
    place(g.helpText, a.left+14,a.listY+13,a.content-28,a.bottom-a.listY-26);

    const int pad = inspectorPad(a), rx = a.right+pad, rw = a.inspector-2*pad;
    int y = a.inspectorY()+(a.shortScreen?12:19);
    const int nameH = edit ? fieldTitleHeight(a) : (a.shortScreen ? 32 : 38);
    if(showComparison && edit){
        place(ctl(FIELD_FAVORITE),rx+rw-34,y-5,34,32);
        y+=34;
    }
    place(g.name,rx,y,rw,nameH);
    y += nameH + 3;
    const int favoriteW=34;
    if(!showComparison || !edit)place(g.oldValue,rx,y,edit?rw-favoriteW-5:rw,20);
    if(showComparison){
        if(review)y+=28;
        place(g.comparison,rx,y,rw,68);
        y+=84;
    }else if(edit){
        place(ctl(FIELD_FAVORITE),rx+rw-favoriteW,y-5,favoriteW,28);
        y+=a.shortScreen?27:34;
    }
    if (edit) {
        const int labelH=valueLabelHeight(a);
        place(g.valueLabel,rx,y,rw,labelH);
        y += labelH+(showComparison?6:0);
        place(g.edit,rx+8,y+5,rw-16,29);
        place(ctl(BOOL_FALSE),rx,y,(rw-6)/2,35);
        place(ctl(BOOL_TRUE),rx+(rw-6)/2+6,y,rw-(rw-6)/2-6,35);
        y += showComparison?48:42;
        const int first=(rw-6)*46/100;
        place(ctl(UNDOONE),rx,y,first,33);
        place(ctl(APPLY),rx+first+6,y,rw-first-6,33);
        y += a.shortScreen ? 40 : 47;
        if (g.tab==4) {
            place(ctl(COPY_KEY),rx,y,(rw-6)/2,30);
            place(ctl(EXPORT_CSV),rx+(rw-6)/2+6,y,rw-(rw-6)/2-6,30);
            y += 37;
        }
    } else if (review) {
        // A computed row can refer to its resource. Its caption is supplied by the review model.
        if(!showComparison)y+=24;
        int primarySave=CONFIRM_SAVE,secondarySave=SAVEAS;
        if(g.demoResource || !g.backupCopyTarget.empty())std::swap(primarySave,secondarySave);
        place(ctl(primarySave),rx,y,rw,33); y+=39;
        if (a.bottom-y>=205) {
            for (int id : std::initializer_list<int>{secondarySave,PATCH_EXPORT,REVIEW_REVERT,UNDOALL}) {
                if(id==REVIEW_REVERT && a.bottom-y>=155)y+=12;
                place(ctl(id),rx,y,rw,30); y+=36;
            }
        } else {
            int half=(rw-6)/2;
            place(ctl(secondarySave),rx,y,half,30); place(ctl(PATCH_EXPORT),rx+half+6,y,rw-half-6,30); y+=36;
            place(ctl(REVIEW_REVERT),rx,y,half,30); place(ctl(UNDOALL),rx+half+6,y,rw-half-6,30); y+=38;
        }
    } else if (backup) {
        y += 26;
        place(ctl(BACKUP_RESTORE),rx,y,rw,33); y+=40;
        place(ctl(BACKUP_CANCEL),rx,y,rw,30);
        y+=36;
    }
    if (!a.shortScreen) y+=9;
    place(g.desc,rx,y,rw,std::max(12,a.bottom-y-10));
    int saveW=footerSaveWidth(a),historyW=footerHistoryWidth(a);
    int footerRight = toolbarEnd;
    if (!review && !help) { footerRight -= saveW; place(ctl(SAVE),footerRight,a.footer+7,saveW,32); footerRight-=16; }
    footerRight-=historyW; place(ctl(HISTORY_REDO),footerRight,a.footer+7,historyW,32);
    footerRight-=historyW+5; place(ctl(HISTORY_UNDO),footerRight,a.footer+7,historyW,32);
    place(g.notice,a.left+25,a.footer+13,(help?toolbarEnd:footerRight)-a.left-34,24);

    visible(g.grid,!help); visible(g.search,edit); visible(FILTER_CHANGED,edit);
    visible(FILTER_FAVORITES,g.tab==4);EnableWindow(ctl(FILTER_FAVORITES),g.doc!=nullptr);
    const bool fieldTools=edit && !noResults;
    visible(FIELD_FAVORITE,fieldTools);
    visible(g.name,!help && !noResults);
    visible(g.oldValue,!help && !noResults && (!showComparison || !edit));
    visible(g.desc,!help && !noResults);
    visible(g.comparison,showComparison);
    visible(CLEAR_FILTERS,noResults);
    visible(g.valueLabel,fieldTools); visible(APPLY,fieldTools); visible(UNDOONE,fieldTools);
    visible(COPY_KEY,g.tab==4 && fieldTools); visible(EXPORT_CSV,g.tab==4);
    if(g.tab==4 && noResults)place(ctl(EXPORT_CSV),a.right,a.toolsY,a.inspector,32);
    EnableWindow(ctl(EXPORT_CSV),g.doc!=nullptr);
    auto* f = g.doc ? g.doc->find(g.selected) : nullptr;
    visible(g.edit,fieldTools&&(!f||!f->is_bool)); visible(BOOL_FALSE,fieldTools&&f&&f->is_bool); visible(BOOL_TRUE,fieldTools&&f&&f->is_bool);
    visible(PRESET99,g.tab==0); visible(PRESET999,g.tab==0); visible(AUTOCAP,g.tab==0&&isRizia());
    visible(PATCH_IMPORT,g.tab==4); visible(PATCH_EXPORT,review); visible(CONFIRM_SAVE,review);
    visible(SAVEAS,review); visible(UNDOALL,review); visible(REVIEW_REVERT,review);
    visible(BACKUP_REFRESH,backup); visible(BACKUP_FOLDER,backup);
    visible(BACKUP_RESTORE,backup); visible(BACKUP_CANCEL,backup&&g.restoreArmed);
    visible(g.helpText,help); visible(HELP_USAGE,help); visible(HELP_LICENSES,help);
    visible(SAVE,!review&&!help); visible(HISTORY_UNDO,!help); visible(HISTORY_REDO,!help);
    bool empty=!help && (backup?g.backups.empty():g.rows.empty()); visible(g.empty,empty);
    if (empty) {
        bool emptyFavorites=g.tab==4&&g.favoritesOnly&&!g.changedOnly&&g.pages[4].query.empty();
        setText(g.empty,!g.doc?L"请拖入 Suzerain 的 .json 存档或 .bak 备份。":backup?L"暂无备份":review?L"暂无修改":
                emptyFavorites?L"当前存档没有已收藏的字段。关闭筛选后可选择字段收藏。":L"无匹配项目");
    }
    if (!help) {
        RECT client{}; GetClientRect(g.grid,&client);
        int avail=MulDiv(client.right,96,g.dpi)-3;
        int widths[4]{};
        auto dc=GetDC(g.grid);
        auto columnWidth=[&](const wchar_t* caption,int insets) {
            return MulDiv(typography::width(dc,g.small,tr(caption)),96,g.dpi)+insets;
        };
        if (backup) {
            widths[0]=std::min(156,avail*40/100); widths[1]=std::min(72,avail/5); widths[2]=avail-widths[0]-widths[1];
        } else if (review) {
            const int budget=std::clamp(avail/5,51,108);
            widths[1]=std::max(budget,columnWidth(L"原值",18));
            widths[2]=std::max(budget,columnWidth(L"保存为",18));
            widths[0]=avail-widths[1]-widths[2];
        } else {
            int typeW=0;
            for(const wchar_t* caption : {L"类型",L"数值",L"开关"})
                typeW=std::max(typeW,columnWidth(caption,16));
            widths[3]=std::clamp(std::max(avail/9,typeW),44,94);
            const int budget=std::clamp(avail/6,48,92);
            widths[1]=std::max(budget,columnWidth(L"原值",18));
            widths[2]=std::max(budget,columnWidth(L"待保存",18));
            widths[0]=avail-widths[1]-widths[2]-widths[3];
            // Let the field name take priority in narrow, verbose locales.
            // Advanced also exposes Type in the keyboard-readable details.
            if(widths[0]<(g.tab==4?180:120)){
                widths[0]+=widths[3];
                widths[3]=0;
            }
        }
        ReleaseDC(g.grid,dc);
        for(int i=0;i<4;++i){
            const int width=px(std::max(0,widths[i]));
            if(ListView_GetColumnWidth(g.grid,i)!=width)ListView_SetColumnWidth(g.grid,i,width);
        }
        if (auto header=ListView_GetHeader(g.grid)) InvalidateRect(header,nullptr,FALSE);
    }
    InvalidateRect(g.win,nullptr,FALSE);
}

void paintInputFrame(HDC dc,RECT box,HWND input,int radius) {
    const bool focused=GetFocus()==input;
    workspaceCard(dc,box,focused?Theme::focus:Theme::input,focused?Theme::focus:glass::mix(Theme::line,Theme::muted,.32),radius);
    if(focused) {
        InflateRect(&box,-px(2),-px(2));
        workspaceCard(dc,box,Theme::input,Theme::input,radius-2);
    }
}

void paintReadingFocus(HDC dc,RECT box,int radius) {
    workspaceCard(dc,box,Theme::focus,Theme::focus,radius);
    InflateRect(&box,-px(2),-px(2));
    workspaceCard(dc,box,Theme::panel,Theme::panel,radius-2);
}

void paintArchiveIcon(HDC dc,int x,int y,int pixels) {
    struct IconCache {
        HICON icon{};
        int size{};
        ~IconCache(){if(icon)DestroyIcon(icon);}
    };
    static IconCache archive;
    if(archive.size!=pixels) {
        HICON next{};
        if(FAILED(LoadIconWithScaleDown(GetModuleHandleW(nullptr),MAKEINTRESOURCEW(101),pixels,pixels,&next)))return;
        if(archive.icon)DestroyIcon(archive.icon);
        archive.icon=next;
        archive.size=pixels;
    }
    DrawIconEx(dc,x,y,archive.icon,pixels,pixels,0,nullptr,DI_NORMAL);
}

void drawComparison(const DRAWITEMSTRUCT& item) {
    const auto data=selectedValues();
    auto dc=item.hDC;
    auto box=item.rcItem;
    fill(dc,box,Theme::panel);
    workspaceCard(dc,box,Theme::head,Theme::head,12);
    const int mid=(box.left+box.right)/2,cy=(box.top+box.bottom)/2;
    icons::draw(dc,icons::Symbol::Arrow,mid-px(9),cy-px(9),px(18),Theme::muted);
    const bool staged=data.after!=L"—";
    for(int i=0;i<2;++i) {
        auto column=box;
        if(i)column.left=mid+px(11);else column.right=mid-px(11);
        const auto name=tr(i?(g.tab==5?L"保存为":L"待保存"):L"原值");
        const auto value=i?data.after:data.before;
        auto caption=column;
        caption.top+=px(6);caption.bottom=cy-px(3);
        literalText(dc,name.c_str(),caption,g.small,Theme::muted,DT_CENTER);
        column.top=cy-px(6);column.bottom-=px(5);
        auto font=data.numeric?g.compactNumber:g.emphasis;
        if(typography::width(dc,font,value)+px(6)>column.right-column.left)
            font=data.numeric?g.tableNumber:g.small;
        literalText(dc,value.c_str(),column,font,i?(staged?Theme::accentInk:Theme::muted):Theme::text,DT_CENTER);
    }
}

void paint() {
    PAINTSTRUCT ps{}; auto dc=BeginPaint(g.win,&ps);
    paintWorkspaceChildBackdrop(dc,g.win);
    auto a=workspaceGeometry();
    const int logoSize=a.compactRail?34:38;
    const auto rail=navigationRail(a);
    const int textX=rail.controlsLeft()+8;
    const int textWidth=rail.controlsWidth()-16;
    const int logoX=a.compactRail?rail.left+(rail.width-logoSize)/2:textX;
    const int logoY=rail.top+(a.shortScreen?7:12);
    // Use the same archive and ribbon as the executable and taskbar. The icon
    // resource supplies a size-appropriate bitmap when the monitor DPI changes.
    paintArchiveIcon(dc,px(logoX),px(logoY),px(logoSize));
    if (!a.compactRail) {
        const int brandX=logoX+logoSize+8;
        const int brandWidth=rail.left+rail.width-rail.inset-brandX;
        drawText(dc,L"Suzerain",rect(brandX,logoY-3,brandWidth,27),g.brand,Theme::sideText);
        drawText(dc,L"Save Studio",rect(brandX+1,logoY+19,brandWidth-1,19),g.small,Theme::sideMuted);
        if (!a.shortScreen) {
            fill(dc,rect(textX,84,textWidth,1),Theme::sideLine);
            drawText(dc,g.doc?campaignLabel(activeStory):tr(L"战役"),rect(textX,101,textWidth,26),g.font,Theme::sideMuted);
            drawText(dc,L"工作区",rect(textX,navY(a,5)-27,textWidth,22),g.small,Theme::sideMuted);
            const int supportRule=a.height-(a.dockAppearance?166:119);
            if(supportRule>navY(a,7)+navStep(a)+6)
                fill(dc,rect(textX,supportRule,textWidth,1),Theme::sideLine);
            drawText(dc,std::wstring(L"v")+APP_VERSION,rect(textX,a.height-39,textWidth,22),g.small,Theme::sideMuted);
        } else {
            drawText(dc,g.doc?campaignLabel(activeStory):tr(L"战役"),rect(textX,55,textWidth,23),g.small,Theme::sideMuted);
        }
    }
    if (a.shortScreen || a.compactRail)
        fill(dc,rect(textX,navY(a,5)-8,textWidth,1),Theme::sideLine);
    int titleWidth=a.content-fileToolbarWidth(a)-12;
    const auto titleFont=typography::width(dc,g.title,tr(pageTitle(g.tab)))>px(titleWidth)?g.bold:g.title;
    drawText(dc,pageTitle(g.tab),rect(a.left,a.shortScreen?5:13,titleWidth,37),titleFont,Theme::text);
    const int pathX=a.left+(a.dockAppearance?a.content*49/100+7:0);
    const int pathY=a.dockAppearance?60:a.shortScreen?59:73;
    icons::draw(dc,icons::Symbol::Document,px(pathX),px(pathY),px(14),Theme::muted);
    if(a.splitResources){
        workspaceCard(dc,rect(a.left,a.headerBottom,a.list,a.toolsY-a.headerBottom-13),Theme::panel,Theme::line,17);
        for(int i=1;i<=2;++i){
            const int x=a.left+6+i*(a.list-7)/3-3;
            fill(dc,rect(x,a.headerBottom+20,1,a.metricHeight-28),Theme::line);
        }
    }
    if(g.tab<7) {
        int listY=g.tab==5?a.toolsY:a.listY;
        workspaceCard(dc,rect(a.left,listY,a.gridWidth(),a.bottom-listY),Theme::panel,Theme::line,14);
        if(GetWindowLongPtrW(g.name,GWL_STYLE)&WS_VISIBLE){
            RECT inspector=rect(a.right,a.inspectorY(),a.inspector,a.bottom-a.inspectorY());
            RECT notes{};GetWindowRect(g.desc,&notes);MapWindowPoints(nullptr,g.win,(POINT*)&notes,2);
            if(g.tab<5)inspector.bottom=std::min<LONG>(inspector.bottom,notes.bottom+px(a.shortScreen?10:16));
            workspaceCard(dc,inspector,Theme::panel,Theme::line,15);
            if(g.tab<5 && a.comparison() && !g.rows.empty()){
                const auto* field=g.doc?g.doc->find(g.selected):nullptr;
                const auto type=field?tr(field->is_bool?L"开关":L"数值"):L"";
                const auto label=g.editingDirty?tr(L"正在编辑"):pending().count(g.selected)?tr(L"待保存"):type;
                const auto icon=g.editingDirty?icons::Symbol::Pencil:pending().count(g.selected)?icons::Symbol::Check:icons::Symbol::Sliders;
                const int x=a.right+inspectorPad(a),y=a.inspectorY()+19;
                icons::draw(dc,icon,px(x),px(y+3),px(16),Theme::accentInk);
                drawText(dc,label,rect(x+22,y,a.inspector-2*inspectorPad(a)-62,22),g.small,Theme::accentInk);
            }
            if(!a.shortScreen){
                RECT divider{notes.left,notes.top-px(7),notes.right,notes.top-px(7)+1};
                fill(dc,divider,Theme::line);
            }
            if(GetFocus()==g.desc){
                InflateRect(&notes,px(4),px(4));
                paintReadingFocus(dc,notes,6);
            }
        }
        if(g.tab<5) {
            paintSearchWell(dc,rect(a.left,a.toolsY,searchWidth(a),32),g.dpi,GetFocus()==g.search);
            if(IsWindowVisible(g.edit)) {
                RECT box{};GetWindowRect(g.edit,&box);MapWindowPoints(nullptr,g.win,(POINT*)&box,2);InflateRect(&box,px(8),px(4));
                paintInputFrame(dc,box,g.edit,10);
            }
        }
    } else {
        const auto panel=rect(a.left,a.listY,a.content,a.bottom-a.listY);
        if(GetFocus()==g.helpText)paintReadingFocus(dc,panel,14);
        else workspaceCard(dc,panel,Theme::panel,Theme::line,14);
    }
    const bool editing=g.editingDirty||!pending().empty();
    const auto status=editing?icons::Symbol::Pencil:icons::Symbol::Document;
    icons::draw(dc,status,px(a.left),px(a.footer+14),px(17),editing?Theme::accentInk:Theme::muted);
    EndPaint(g.win,&ps);
}
