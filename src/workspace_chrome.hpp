#pragma once

// All layout measurements are device-independent pixels.
struct WorkspaceGeometry {
    int width, height, rail, gap, left, right, inspector, content, list;
    int headerBottom, metricHeight, presetsY, toolsY, listY, bottom, footer;
    bool compactRail, shortScreen, dockAppearance, splitResources;
    int inspectorY() const { return splitResources ? headerBottom : toolsY; }
    int resourceWidth() const { return splitResources ? list : content; }
    bool comparison() const { return !shortScreen && inspector>=234 && bottom-inspectorY()>=394; }
    bool emptyFilter() const {
        return g.tab<5 && g.doc && g.rows.empty() &&
               (g.changedOnly || !g.pages[g.tab].query.empty() || (g.tab==4 && g.favoritesOnly));
    }
    int gridWidth() const { return emptyFilter() ? content : list; }
};

bool stackAdvancedFilters(const WorkspaceGeometry& a) { return g.tab==4 && a.list<560; }

struct NavigationRail {
    int left, top, width, height, inset;
    int controlsLeft() const { return left+inset; }
    int controlsWidth() const { return width-2*inset; }
};

NavigationRail navigationRail(const WorkspaceGeometry& a) {
    const int left=a.compactRail?5:10;
    const int top=a.compactRail?6:a.shortScreen?7:10;
    const int right=a.rail+(a.compactRail?1:5);
    return {left,top,right-left,a.height-2*top,a.compactRail?3:7};
}

WorkspaceGeometry workspaceGeometry() {
    RECT bounds{};
    GetClientRect(g.win, &bounds);
    WorkspaceGeometry a{};
    a.width = MulDiv(bounds.right, 96, g.dpi);
    a.height = MulDiv(bounds.bottom, 96, g.dpi);
    a.shortScreen = a.height < 610;
    a.compactRail = a.width < 1000 || a.height < 435;
    a.rail = a.compactRail ? 56 : (a.width < 1100 ? 182 : 212);
    a.dockAppearance = !a.compactRail && a.height>=668 &&
                       navigationRail(a).controlsWidth()-6>=g.appearanceWidth;
    const bool spacious = a.width >= 1140 && a.height >= 710;
    a.gap = a.width < 800 ? 9 : spacious ? 20 : 14;
    int margin = a.width < 900 ? 12 : spacious ? 24 : 20;
    a.left = a.rail + margin;
    a.content = a.width - a.left - margin;
    a.inspector = std::clamp(a.content / 3, 180, 316);
    a.right = a.width - margin - a.inspector;
    a.list = a.right - a.left - a.gap;
    a.headerBottom = a.shortScreen ? 78 : a.dockAppearance ? 92 : 104;
    a.splitResources = g.tab==0 && a.height>=668 && a.list>=582;
    if (g.tab == 0 && a.height >= 540)
        a.metricHeight = a.height < 668 ? 60 : 100;
    a.presetsY = a.headerBottom + (a.metricHeight ? a.metricHeight + 11 : 0);
    a.toolsY = g.tab == 0 ? a.presetsY + (a.splitResources?55:39) : a.headerBottom;
    a.listY = a.toolsY + (spacious ? 46 : 40);
    if(stackAdvancedFilters(a))a.listY+=36;
    a.footer = a.height - (a.shortScreen ? 46 : 54);
    a.bottom = a.footer - 10;
    return a;
}

void fill(HDC dc, RECT bounds, COLORREF color) {
    HBRUSH brush = CreateSolidBrush(color);
    FillRect(dc, &bounds, brush);
    DeleteObject(brush);
}

// The extra eight DIPs belong to the gap between capsules so all four
// commands retain their original width at every window size.
int fileToolbarWidth(const WorkspaceGeometry& a) { return std::min(465,a.content*62/100)+8; }
int footerHistoryWidth(const WorkspaceGeometry& a) { return a.width<820?58:80; }
int footerSaveWidth(const WorkspaceGeometry& a) { return a.width<820?107:155; }
constexpr int guideSegmentWidth=108, guideSegmentGap=2, guideSegmentInset=3;

// Content surfaces use a solid fill. Only controls that float over this
// workspace use the optical material, so numerals retain a constant backdrop.
// GDI+ keeps the corner edges smooth at fractional Windows display scales.
void roundSurface(HDC dc,RECT box,COLORREF face,COLORREF edge,int radius,int stroke=1) {
    using namespace Gdiplus;
    const int w=box.right-box.left,h=box.bottom-box.top;
    if(w<=0 || h<=0)return;
    const REAL diameter=static_cast<REAL>(std::min({w,h,2*radius})-stroke);
    if(diameter<1){fill(dc,box,face);return;}
    Graphics graphics(dc);
    graphics.SetPageUnit(UnitPixel);
    graphics.SetSmoothingMode(SmoothingModeAntiAlias);
    graphics.SetPixelOffsetMode(PixelOffsetModeHalf);
    const REAL x=box.left+.5f*stroke,y=box.top+.5f*stroke;
    const REAL right=x+w-stroke-diameter,bottom=y+h-stroke-diameter;
    GraphicsPath path;
    path.AddArc(x,y,diameter,diameter,180,90);
    path.AddArc(right,y,diameter,diameter,270,90);
    path.AddArc(right,bottom,diameter,diameter,0,90);
    path.AddArc(x,bottom,diameter,diameter,90,90);
    path.CloseFigure();
    Color inside,outline;inside.SetFromCOLORREF(face);outline.SetFromCOLORREF(edge);
    SolidBrush brush(inside);graphics.FillPath(&brush,&path);
    Pen pen(outline,static_cast<REAL>(stroke));graphics.DrawPath(&pen,&path);
}
void workspaceCard(HDC dc,RECT box,COLORREF face,COLORREF edge,int radius) {
    roundSurface(dc,box,face,edge,px(radius));
}

// Buttons in the same capsule share a surface. The wider gap after Folder
// leaves room for both rounded ends and a strip of exposed canvas.
constexpr int fileButtonGap=2, fileGroupGap=22;
std::array<int,4> fileActionWidths(int width) {
    const int usable=width-fileGroupGap-2*fileButtonGap,unit=usable/10;
    return {2*unit,2*unit,3*unit,usable-7*unit};
}
int fileActionGap(int id) { return id==FOLDER?fileGroupGap:fileButtonGap; }

void drawWorkspaceBackdrop(HDC dc, const RECT& client, const WorkspaceGeometry& a) {
    glass::wash(dc,client,Theme::bg);
    const auto rail=navigationRail(a);
    glass::surface(dc,rect(rail.left,rail.top,rail.width,rail.height),Theme::sidebar,px(a.compactRail?24:26));
    const int end=a.left+a.content;
    const int toolbarWidth=fileToolbarWidth(a);
    const int toolbarY=a.shortScreen?7:18;
    const int first=end-toolbarWidth;
    const auto widths=fileActionWidths(toolbarWidth);
    const int localWidth=widths[0]+widths[1]+fileButtonGap;
    const int openStart=first+localWidth+fileGroupGap;
    glass::surface(dc,rect(first-3,toolbarY-3,localWidth+6,38),Theme::panel,px(19));
    glass::surface(dc,rect(openStart-3,toolbarY-3,end-openStart+6,38),Theme::panel,px(19));
    if(g.tab==7) {
        const int width=2*(guideSegmentWidth+guideSegmentInset)+guideSegmentGap;
        glass::surface(dc,rect(a.left,a.toolsY,width,32),Theme::panel,px(16));
    } else {
        const int width=2*footerHistoryWidth(a)+5;
        const int right=end-(g.tab==5?0:footerSaveWidth(a)+16);
        glass::surface(dc,rect(right-width-4,a.footer+3,width+8,40),Theme::panel,px(20));
        if(g.tab!=5)
            glass::surface(dc,rect(end-footerSaveWidth(a)-4,a.footer+3,footerSaveWidth(a)+8,40),Theme::panel,px(20));
    }
    const int endRule=g.tab==7?end:end-2*footerHistoryWidth(a)-(g.tab==5?0:footerSaveWidth(a)+16)-22;
    if(endRule>a.left)fill(dc,rect(a.left,a.footer+1,endRule-a.left,1),glass::mix(Theme::bg,Theme::line,.70));
}

// Track the moving selection in rail coordinates so the button HWNDs and the
// exposed sliver of glass between them share one lens and one animation clock.
namespace railMotion {
constexpr UINT_PTR timer=0x524e;
constexpr DWORD duration=160;
struct Slide {
    RECT frame{},target{};
    LONG startY{};
    ULONGLONG since{};
    bool active=false;
} slide;

RECT lensBounds(HWND button) {
    RECT box{};
    GetClientRect(button,&box);
    MapWindowPoints(button,g.win,reinterpret_cast<POINT*>(&box),2);
    InflateRect(&box,-px(1),-px(2));
    return box;
}
void repaint(const RECT& first,const RECT& second) {
    RECT area{};
    UnionRect(&area,&first,&second);
    RedrawWindow(g.win,&area,nullptr,RDW_INVALIDATE|RDW_NOERASE|RDW_ALLCHILDREN);
}
void settle() {
    if(!slide.active)return;
    KillTimer(g.win,timer);
    slide.active=false;
    repaint(slide.frame,slide.target);
}
void begin(int previous,int next) {
    if(previous==next)return;
    const auto old=ctl(NAV_BASE+previous),selected=ctl(NAV_BASE+next);
    const auto from=slide.active?slide.frame:lensBounds(old);
    settle();
    if(!glass::followsPointer() || std::abs(next-previous)!=1 || (previous<5)!=(next<5) ||
       !IsWindowVisible(old) || !IsWindowVisible(selected) || IsIconic(g.win))return;
    const auto to=lensBounds(selected);
    if(IsRectEmpty(&from) || IsRectEmpty(&to) || from.left!=to.left || from.right!=to.right ||
       from.top==to.top || !SetTimer(g.win,timer,16,nullptr))return;
    slide={from,to,from.top,GetTickCount64(),true};
}
void advance(ULONGLONG now) {
    if(!slide.active)return;
    const auto elapsed=now-slide.since;
    if(!glass::followsPointer() || elapsed>=duration) {settle();return;}
    const double t=double(elapsed)/duration;
    const double eased=t*t*(3.-2.*t);
    const LONG y=slide.startY+LONG(std::lround((slide.target.top-slide.startY)*eased));
    if(y==slide.frame.top)return;
    const auto previous=slide.frame;
    slide.frame=slide.target;
    OffsetRect(&slide.frame,0,y-slide.target.top);
    repaint(previous,slide.frame);
}
void selectionLens(HDC dc,const RECT& lens,BYTE opacity) {
    const int width=lens.right-lens.left,height=lens.bottom-lens.top;
    if(width<2 || height<2)return;
    const int radius=std::min(width,height)/2;
    glass::tintSegment(dc,lens,radius,Theme::accent,opacity);
    // A narrow upper-left reflection and a soft lower-right edge give the
    // selected capsule depth; the center transmits the rail around its label.
    static glass::Dib edge;
    static int palette=-1;
    if(edge.width!=width || edge.height!=height || palette!=Theme::index()) {
        if(!edge.size(dc,width,height))return;
        palette=Theme::index();
        const double scale=std::clamp(radius/16.,.8,2.8);
        const auto shade=glass::mix(Theme::accent,RGB(18,26,42),.66);
        GdiFlush();
        for(int y=0;y<height;++y)for(int x=0;x<width;++x) {
            double nx,ny;
            const double d=glass::contour(x+.5-width*.5,y+.5-height*.5,width*.5,height*.5,radius,nx,ny);
            const double profile=std::max(0.,1.-std::abs(d/scale+.83)/1.05)*std::clamp(.5-d,0.,1.);
            const double u=(x+.5)/width;
            const double key=std::max(0.,-.48*nx-.88*ny)*glass::bump((u-.30)/.32);
            const double lower=std::max(0.,.40*nx+.92*ny)*glass::bump((u-.69)/.35);
            double a=0,r=0,g=0,b=0;
            glass::pigment(a,r,g,b,shade,profile*lower*(Theme::dark()?.46:.29));
            glass::pigment(a,r,g,b,RGB(255,255,255),profile*key*(Theme::dark()?.53:.86));
            edge.pixels[y*width+x]=glass::argb(a,r,g,b);
        }
    }
    GdiAlphaBlend(dc,lens.left,lens.top,width,height,edge.dc,0,0,width,height,{AC_SRC_OVER,0,255,AC_SRC_ALPHA});
}
void paint(HDC dc,POINT origin,const RECT& client) {
    auto lens=slide.frame;
    OffsetRect(&lens,-origin.x,-origin.y);
    RECT overlap{};
    if(!IntersectRect(&overlap,&client,&lens))return;
    const int saved=SaveDC(dc);
    if(!saved)return;
    IntersectClipRect(dc,overlap.left,overlap.top,overlap.right,overlap.bottom);
    const int radius=(lens.bottom-lens.top)/2;
    selectionLens(dc,lens,35);
    // The near bevel catches the light as the lens travels up or down.
    const POINT light{lens.left+(lens.right-lens.left)/3,
                      slide.target.top>slide.startY?lens.bottom-1:lens.top};
    glass::glint(dc,lens,radius,light);
    RestoreDC(dc,saved);
}
} // namespace railMotion

// The parent and its child HWNDs sample the same background at their native
// coordinates. This keeps a floating toolbar continuous through button repaints.
void paintWorkspaceChildBackdrop(HDC dc, HWND child) {
    struct Backdrop {
        HDC dc{};
        HBITMAP bitmap{};
        SIZE size{};
        UINT dpi{};
        int theme=-1,page=-1,finish=-1;
        ~Backdrop() { if(dc)DeleteDC(dc); if(bitmap)DeleteObject(bitmap); }
    };
    static Backdrop cache;
    RECT area{},part{};
    GetClientRect(g.win,&area);
    if(area.right<=0 || area.bottom<=0)return;
    const int finish=static_cast<int>(glass::effectiveFinish());
    const int page=g.tab==7?7:g.tab==5?5:0;
    if(cache.size.cx!=area.right || cache.size.cy!=area.bottom || !cache.bitmap) {
        if(!cache.dc)cache.dc=CreateCompatibleDC(dc);
        auto bitmap=cache.dc?CreateCompatibleBitmap(dc,area.right,area.bottom):nullptr;
        if(!bitmap){
            GetClientRect(child,&part); fill(dc,part,Theme::bg); return;
        }
        SelectObject(cache.dc,bitmap);
        if(cache.bitmap)DeleteObject(cache.bitmap);
        cache.bitmap=bitmap; cache.size={area.right,area.bottom}; cache.theme=-1;
    }
    if(cache.theme!=Theme::index() || cache.page!=page || cache.dpi!=g.dpi || cache.finish!=finish) {
        drawWorkspaceBackdrop(cache.dc,area,workspaceGeometry());
        cache.theme=Theme::index();cache.page=page;cache.dpi=g.dpi;cache.finish=finish;
    }
    POINT origin{};
    MapWindowPoints(child,g.win,&origin,1);
    GetClientRect(child,&part);
    BitBlt(dc,0,0,part.right,part.bottom,cache.dc,origin.x,origin.y,SRCCOPY);
    if(railMotion::slide.active && glass::followsPointer()) {
        const auto id=GetDlgCtrlID(child);
        if(child==g.win || (id>=NAV_BASE && id<NAV_BASE+8))railMotion::paint(dc,origin,part);
    }
}

// Monochrome navigation symbols also identify pages when the sidebar collapses.
void navSymbol(HDC dc, int id, int x, int y, COLORREF color) {
    using icons::Symbol;
    static constexpr Symbol navigation[] = {Symbol::Economy, Symbol::Inventory, Symbol::People,
        Symbol::Globe, Symbol::Sliders, Symbol::Review, Symbol::Archive, Symbol::Book, Symbol::Heart};
    Symbol symbol;
    if(isNeutralLens() && id==1)symbol=Symbol::Pulse;
    else if(isNeutralLens() && id==3)symbol=Symbol::Document;
    else if (id>=0 && id<static_cast<int>(std::size(navigation))) symbol=navigation[id];
    else switch (id) {
        case RELOAD: symbol=Symbol::Reload; break;
        case FOLDER: symbol=Symbol::Folder; break;
        case OPEN: symbol=Symbol::Open; break;
        case LATEST: symbol=Symbol::Saves; break;
        case HISTORY_UNDO: symbol=Symbol::Undo; break;
        case HISTORY_REDO: symbol=Symbol::Redo; break;
        default: return;
    }
    icons::draw(dc,symbol,x,y,px(18),color);
}

void drawResourceCard(const DRAWITEMSTRUCT& item);
void drawButtonFace(const DRAWITEMSTRUCT* d) {
    if(resourceControl(d->CtlID)){drawResourceCard(*d);return;}
    int id = d->CtlID;
    bool disabled = d->itemState & ODS_DISABLED;
    bool hover = GetPropW(d->hwndItem, L"RiziaHover") != nullptr;
    bool down = d->itemState & ODS_SELECTED;
    bool nav = (id >= NAV_BASE && id < NAV_BASE + 8) || id==SUPPORT_AUTHOR;
    bool activeNav = id==NAV_BASE+g.tab;
    bool check = id == AUTOCAP || id == FILTER_CHANGED;
    bool checked = id == AUTOCAP ? g.autoCap : g.changedOnly;
    bool toggle = (id == BOOL_FALSE && !g.boolValue) || (id == BOOL_TRUE && g.boolValue) ||
                  (id == FILTER_FAVORITES && g.favoritesOnly) ||
                  (id == FIELD_FAVORITE && g.favorites.count(g.selected));
    const bool emphasizeApply=g.editingDirty;
    const bool preset=id==PRESET99 || id==PRESET999;
    const bool inSummary=(preset || id==AUTOCAP) && workspaceGeometry().splitResources;
    const bool primarySave=(g.demoResource||!g.backupCopyTarget.empty())?id==SAVEAS:id==CONFIRM_SAVE;
    bool primary = (id == LATEST && !g.doc) || (id == APPLY && emphasizeApply) || primarySave || id == BACKUP_RESTORE ||
                   (id == SAVE && !g.editingDirty && !pending().empty());
    const bool fileAction=id==FOLDER || id==RELOAD || id==OPEN || id==LATEST;
    const bool history=id==HISTORY_UNDO || id==HISTORY_REDO;
    const bool guideSegment=id==HELP_USAGE || id==HELP_LICENSES;
    const bool selectedGuide=guideSegment && (id==HELP_LICENSES)==g.licenseMode;
    bool quiet = fileAction || id==UNDOONE || id==FIELD_FAVORITE || history;
    bool inspector = id==APPLY || id==UNDOONE || id==BOOL_FALSE || id==BOOL_TRUE ||
                     id==SAVEAS || id==CONFIRM_SAVE || id==PATCH_EXPORT || id==REVIEW_REVERT ||
                     id==UNDOALL || id==BACKUP_RESTORE || id==BACKUP_CANCEL || id==COPY_KEY || (id==EXPORT_CSV && !workspaceGeometry().emptyFilter()) || id==FIELD_FAVORITE;
    COLORREF surface = nav ? Theme::sidebar : inspector ? Theme::panel : Theme::bg;
    COLORREF bg = quiet ? surface : Theme::input, border = quiet ? surface : Theme::line, fg = Theme::text;
    if (nav) {
        bg = activeNav ? Theme::select : hover ? Theme::sideHover : Theme::sidebar;
        border = bg; fg = activeNav ? Theme::onAccent : Theme::sideText;
    } else if (primary) {
        bg = border = hover || down ? Theme::accentHover : Theme::accent; fg = Theme::onAccent;
    } else if (toggle || hover || down) {
        bg = toggle ? Theme::select : Theme::hover; border = toggle ? Theme::accent : Theme::line;
    } else if (check) {
        bg = border = Theme::bg;
    }
    if (disabled) { bg = quiet ? surface : Theme::stripe; fg = Theme::dim; border = quiet ? surface : Theme::line; }
    RECT r = d->rcItem;
    if(inspector || inSummary || id==CLEAR_FILTERS)fill(d->hDC,r,Theme::panel);
    else paintWorkspaceChildBackdrop(d->hDC,d->hwndItem);
    const bool grouped=nav || fileAction || history || id==SAVE || guideSegment;
    const bool material=glass::enabled();
    RECT lens=r;
    if(nav)InflateRect(&lens,-px(1),-px(2));
    const int lensRadius=nav?int(lens.bottom-lens.top)/2:px(16);
    if(down && !disabled && (grouped || id==APPEARANCE))
        InflateRect(&lens,-px(2),-px(1));
    if(nav && (activeNav || hover || down)) {
        if(activeNav && material) {
            // Keep the rail's reflection continuous through the selection.
            // Only its pigment, leading mark and type weight identify the page.
            if(!railMotion::slide.active || !glass::followsPointer())
                railMotion::selectionLens(d->hDC,lens,down?54:35);
            fg=Theme::sideText;
        } else if(activeNav)
            glass::surface(d->hDC,lens,down?Theme::accentHover:Theme::accent,lensRadius,true);
        else if(material)
            glass::tintSegment(d->hDC,lens,lensRadius,Theme::accent,down?44:28);
        else
            workspaceCard(d->hDC,lens,Theme::sideHover,Theme::sideHover,15);
    } else if(guideSegment) {
        if(selectedGuide) {
            if(material)glass::tintSegment(d->hDC,lens,lensRadius,Theme::accent,Theme::dark()?40:49);
            else workspaceCard(d->hDC,lens,Theme::accent,Theme::accent,13);
            fg=material?Theme::text:Theme::onAccent;
        } else if(hover || down) {
            if(material)glass::tintSegment(d->hDC,lens,lensRadius,Theme::accent,down?35:22);
            else workspaceCard(d->hDC,lens,Theme::hover,Theme::line,13);
        }
    } else if(grouped) {
        if(material && primary && !disabled) {
            glass::surface(d->hDC,lens,bg,px(16),true);
        } else if(material && !disabled && (hover || down || id==LATEST || id==SAVE)) {
            const BYTE restingTint=id==SAVE?28:18;
            glass::tintSegment(d->hDC,lens,px(16),Theme::accent,down?48:hover?32:restingTint);
        } else if(primary || (!disabled && (hover || down))) {
            const auto face=down && !primary?Theme::select:bg;
            workspaceCard(d->hDC,lens,face,border,16);
        } else if((id==LATEST || id==SAVE) && !disabled) {
            workspaceCard(d->hDC,r,Theme::select,glass::mix(Theme::select,Theme::accent,.17),16);
        }
    } else if(id==APPEARANCE) {
        glass::surface(d->hDC,lens,hover?Theme::select:Theme::input,px(14));
    } else if(preset || id==CLEAR_FILTERS || (id==APPLY && !primary)) {
        const auto face=disabled?Theme::head:down?Theme::select: hover?glass::mix(Theme::select,Theme::accent,.09):
                        id==APPLY||id==CLEAR_FILTERS?Theme::select:Theme::head;
        workspaceCard(d->hDC,r,face,face,10);
        fg=disabled?Theme::dim:Theme::accentInk;
    } else if(!check && (!quiet || toggle || hover || down || primary)) {
        if(id==UNDOALL && !disabled)fg=Theme::red;
        workspaceCard(d->hDC,r,bg,border,10);
    }
    if(hover && !disabled && material && (grouped || id==APPEARANCE)) {
        glass::glint(d->hDC,lens,nav?lensRadius:px(15),glassPointer(d->hwndItem),down);
    }
    if((id==LATEST || id==SAVE) && !primary && !disabled)fg=Theme::accentInk;
    RECT tx = r;
    if (nav) {
        bool compact = r.right - r.left < px(64);
        const bool longSupport=id==SUPPORT_AUTHOR && !compact &&
            typography::width(d->hDC,g.font,textOf(d->hwndItem))>r.right-r.left-px(47);
        int glyphX = compact ? (r.right - px(18)) / 2 : px(longSupport?6:13);
        const int glyphY=(r.bottom-px(18))/2;
        const auto iconInk=activeNav?(material?Theme::accentInk:fg):Theme::sideMuted;
        if(activeNav) {
            const int mid=r.bottom/2;
            RECT mark{lens.left+px(5),mid-px(6),lens.left+px(8),mid+px(6)};
            workspaceCard(d->hDC,mark,iconInk,iconInk,2);
        }
        navSymbol(d->hDC,id==SUPPORT_AUTHOR?8:id-NAV_BASE,glyphX,glyphY,iconInk);
        if (!compact) {
            tx.left += px(longSupport?27:42); tx.right -= px(5);
            auto title=textOf(d->hwndItem);
            if(id==NAV_BASE+5 && g.previewCount) {
                auto count=std::to_wstring(g.previewCount);
                int badgeWidth=px(12+8*static_cast<int>(count.size()));
                RECT badge{r.right-px(8)-badgeWidth,r.bottom/2-px(9),r.right-px(8),r.bottom/2+px(9)};
                rounded(d->hDC,badge,Theme::select,Theme::select,15);
                drawText(d->hDC,count,badge,g.small,Theme::accentInk,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
                tx.right=badge.left-px(4);
                title=tr(L"修改预览");
            }
            drawText(d->hDC, title, tx, longSupport?g.small:activeNav?g.emphasis:g.font, fg);
        }
    } else if(id==APPEARANCE) {
        const bool compact=workspaceGeometry().compactRail;
        const int cy=(r.top+r.bottom)/2;
        RECT mark{px(9),cy-px(6),px(21),cy+px(6)};
        workspaceCard(d->hDC,mark,Theme::accent,Theme::accent,6);
        RECT shine{px(11),cy-px(4),px(15),cy};
        workspaceCard(d->hDC,shine,glass::mix(Theme::accent,Theme::onAccent,.65),Theme::accent,2);
        tx.left=px(27);tx.right-=px(17);
        auto caption=textOf(d->hwndItem);
        if(compact || typography::width(d->hDC,g.small,caption)>tx.right-tx.left)
            caption=Theme::name(Theme::index());
        drawText(d->hDC,caption,tx,g.small,fg);
        int x=r.right-px(11);
        auto pen=CreatePen(PS_SOLID,std::max(1,px(1)),Theme::muted);auto old=SelectObject(d->hDC,pen);
        MoveToEx(d->hDC,x-px(3),cy-px(2),nullptr);LineTo(d->hDC,x,cy+px(1));LineTo(d->hDC,x+px(3),cy-px(2));
        SelectObject(d->hDC,old);DeleteObject(pen);
    } else {
        if (check) {
            int y = (r.bottom - px(15)) / 2;
            RECT box{px(5), y, px(20), y + px(15)};
            rounded(d->hDC, box, checked ? Theme::accent : Theme::input, checked ? Theme::accent : Theme::dim, 5);
            if (checked) {
                auto pen = CreatePen(PS_SOLID, px(2), Theme::onAccent);
                auto old = SelectObject(d->hDC, pen);
                MoveToEx(d->hDC, px(8), y+px(8), nullptr); LineTo(d->hDC, px(11), y+px(11));
                LineTo(d->hDC, px(17), y+px(4)); SelectObject(d->hDC, old); DeleteObject(pen);
            }
            tx.left += px(25);
        }
        const auto caption=textOf(d->hwndItem);
        const auto font=(primary || selectedGuide || toggle)?g.emphasis:g.font;
        const bool star=id==FIELD_FAVORITE;
        const bool boolChoice=id==BOOL_FALSE || id==BOOL_TRUE;
        if(star || (boolChoice && toggle) || fileAction || history) {
            const int textWidth=typography::width(d->hDC,font,caption);
            const int groupWidth=px(22)+textWidth;
            const bool showLabel=groupWidth+px(10)<=r.right-r.left;
            if(star || showLabel) {
                const int iconX=(r.right-r.left-(showLabel?groupWidth:px(18)))/2;
                const int iconY=(r.bottom-px(18))/2;
                if(star || boolChoice) {
                    const auto symbol=star?(toggle?icons::Symbol::StarFilled:icons::Symbol::Star):icons::Symbol::Check;
                    if(!disabled)fg=Theme::accentInk;
                    icons::draw(d->hDC,symbol,iconX,iconY,px(18),fg);
                }else navSymbol(d->hDC,id,iconX,iconY,fg);
                tx.left=iconX+px(22);
                tx.right=showLabel?tx.left+textWidth+px(2):tx.left;
            } else if(!boolChoice && textWidth+px(6)>r.right-r.left) {
                navSymbol(d->hDC,id,(r.right-px(18))/2,(r.bottom-px(18))/2,fg);
                tx.right=tx.left;
            }
        }
        drawText(d->hDC, caption, tx, font, fg,
                 (check ? DT_LEFT : DT_CENTER) | DT_VCENTER | DT_SINGLELINE);
    }
    if ((d->itemState & ODS_FOCUS) && !(d->itemState & ODS_NOFOCUSRECT) && !disabled) {
        RECT focus = lens; InflateRect(&focus, -px(3), -px(3));
        const bool onAccent=primary || (!material && (activeNav || selectedGuide));
        auto pen=CreatePen(PS_SOLID,std::max(1,px(2)),onAccent?Theme::onAccent:Theme::focus);
        auto oldPen=SelectObject(d->hDC,pen);auto oldBrush=SelectObject(d->hDC,GetStockObject(HOLLOW_BRUSH));
        const int diameter=grouped||id==APPEARANCE?std::max(px(6),2*lensRadius-px(6)):px(12);
        RoundRect(d->hDC,focus.left,focus.top,focus.right,focus.bottom,diameter,diameter);
        SelectObject(d->hDC,oldBrush);SelectObject(d->hDC,oldPen);DeleteObject(pen);
    }
}

void drawButton(const DRAWITEMSTRUCT* d) {
    if(!resourceControl(d->CtlID) && (d->CtlID<NAV_BASE || d->CtlID>=NAV_BASE+8)) {drawButtonFace(d);return;}
    // Present the rail, lens, icon and type together. A button's parent DC
    // may expose neighboring rows, or only a dirty strip of this button.
    const RECT bounds=d->rcItem;
    const int w=bounds.right-bounds.left,h=bounds.bottom-bounds.top;
    if(w<=0 || h<=0)return;
    static glass::Dib navigationFrame,cardFrames[3];
    auto& frame=resourceControl(d->CtlID)?cardFrames[d->CtlID-RESOURCE_FIRST]:navigationFrame;
    if(frame.size(d->hDC,w,h)) {
        auto layer=*d;
        layer.hDC=frame.dc;
        layer.rcItem={0,0,w,h};
        drawButtonFace(&layer);
        BitBlt(d->hDC,bounds.left,bounds.top,w,h,frame.dc,0,0,SRCCOPY);
    } else {
        const int saved=SaveDC(d->hDC);
        if(!saved)return;
        IntersectClipRect(d->hDC,bounds.left,bounds.top,bounds.right,bounds.bottom);
        drawButtonFace(d);
        RestoreDC(d->hDC,saved);
    }
}

void literalText(HDC dc,const wchar_t* value,RECT r,HFONT font,COLORREF color,UINT align=DT_LEFT) {
    auto old=SelectObject(dc,font);
    SetBkMode(dc,TRANSPARENT); SetTextColor(dc,color);
    DrawTextW(dc,value,-1,&r,align|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS|DT_NOPREFIX);
    SelectObject(dc,old);
}

UINT gridAlignment(int col) {
    if(col==0 || (g.tab==6 && col==2)) return DT_LEFT;
    if(g.tab<5 && col==3) return DT_CENTER;
    return DT_RIGHT;
}

// Only visible rows need their values. Native accessibility and keyboard
// navigation use the same text provider as this custom draw path.
void drawWorkspaceRow(NMLVCUSTOMDRAW& item) {
    auto dc=item.nmcd.hdc;
    int row=static_cast<int>(item.nmcd.dwItemSpec);
    RECT r{}; if(!ListView_GetItemRect(g.grid,row,&r,LVIR_BOUNDS)) return;
    RECT view{};GetClientRect(g.grid,&view);r.left=0;r.right=view.right;
    auto state=ListView_GetItemState(g.grid,row,LVIS_SELECTED|LVIS_FOCUSED);
    bool selected=(state&LVIS_SELECTED)!=0;
    bool changed=g.tab==5 || (g.tab<5 && row>=0 && row<(int)g.rows.size() && pending().count(g.rows[row]));
    fill(dc,r,Theme::panel);
    if(selected) {
        RECT band=r;
        InflateRect(&band,-px(3),-px(2));
        workspaceCard(dc,band,Theme::select,glass::mix(Theme::select,Theme::accent,.20),7);
    }
    if(selected) {
        RECT mark{r.left+px(6),r.top+px(10),r.left+px(9),r.bottom-px(10)};
        workspaceCard(dc,mark,Theme::accent,Theme::accent,2);
    }
    auto header=ListView_GetHeader(g.grid);
    for(int col=0;col<Header_GetItemCount(header);++col) {
        RECT cell{};Header_GetItemRect(header,col,&cell);
        if(cell.right<=cell.left)continue;
        MapWindowPoints(header,g.grid,reinterpret_cast<POINT*>(&cell),2);
        cell.top=r.top;cell.bottom=r.bottom;
        cell.left+=px(col==0?12:5);cell.right-=px(col==3?4:11);
        const auto text=gridCell(row,col);
        const auto* value=text.c_str();
        COLORREF ink=col==0?Theme::text:Theme::muted;
        if((col==2 && changed) || (col==0 && selected))ink=Theme::accentInk;
        HFONT face=col==3?g.small:g.font;
        if(col==0 && selected)face=g.emphasis;
        if(g.tab<=5 && (col==1 || col==2) && ((*value>=L'0' && *value<=L'9') || *value==L'-' || *value==L'+'))
            face=g.tableNumber;
        if(col==2 && changed){
            const int labelWidth=typography::width(dc,face,value);
            if(labelWidth+px(12)<=cell.right-cell.left){
                const int mid=(cell.top+cell.bottom)/2;
                RECT chip{cell.right-labelWidth-px(10),mid-px(11),cell.right+px(4),mid+px(11)};
                const auto tone=glass::mix(Theme::panel,Theme::accent,selected?.19:.11);
                workspaceCard(dc,chip,tone,tone,7);
                cell.right-=px(3);
            }
        }
        if(col==0 && (g.tab==4 || g.tab==5) && r.bottom-r.top>=px(48) &&
           row>=0 && row<static_cast<int>(g.rows.size())){
            // The key disambiguates similarly named fields without changing
            // the virtual list's type-to-select or clipboard text.
            const auto key=wide(g.rows[row]);
            if(key!=text){
                auto detail=cell;
                detail.top=(cell.top+cell.bottom)/2;
                detail.bottom-=px(3);
                literalText(dc,key.c_str(),detail,g.small,Theme::muted);
                cell.top+=px(3);
                cell.bottom=detail.top+px(2);
                face=g.emphasis;
            }
        }
        if(col==2 && changed && cell.right-cell.left>typography::width(dc,face,text)+px(30)){
            icons::draw(dc,icons::Symbol::Arrow,cell.left,(cell.top+cell.bottom-px(15))/2,px(15),Theme::muted);
        }
        literalText(dc,value,cell,face,ink,gridAlignment(col));
    }
    if(!selected) {
        RECT rule{px(13),r.bottom-1,r.right-px(9),r.bottom};fill(dc,rule,glass::mix(Theme::line,Theme::panel,.29));
    }
    if((state&LVIS_FOCUSED) && GetFocus()==g.grid) {
        auto pen=CreatePen(PS_SOLID,std::max(1,px(1)),Theme::focus);auto old=SelectObject(dc,pen);
        auto brush=SelectObject(dc,GetStockObject(HOLLOW_BRUSH));
        RoundRect(dc,r.left+px(3),r.top+px(2),r.right-px(3),r.bottom-px(2),px(10),px(10));
        SelectObject(dc,brush);SelectObject(dc,old);DeleteObject(pen);
    }
}

void fillGridRemainder(HDC dc) {
    RECT area{};GetClientRect(g.grid,&area);
    RECT last{};
    int count=ListView_GetItemCount(g.grid);
    if(count && ListView_GetItemRect(g.grid,count-1,&last,LVIR_BOUNDS)) area.top=std::max<LONG>(0,last.bottom);
    else {
        auto header=ListView_GetHeader(g.grid);GetWindowRect(header,&last);
        MapWindowPoints(nullptr,g.grid,reinterpret_cast<POINT*>(&last),2);area.top=last.bottom;
    }
    if(area.bottom>area.top)fill(dc,area,Theme::panel);
}

void paintWorkspaceHeader(HWND h,HDC dc) {
    RECT all{};GetClientRect(h,&all);fill(dc,all,Theme::panel);
    workspaceCard(dc,all,Theme::head,Theme::head,9);
    for(int col=0;col<Header_GetItemCount(h);++col) {
        RECT cell{};Header_GetItemRect(h,col,&cell);
        if(cell.right<=cell.left)continue;
        wchar_t title[128]{};
        HDITEMW item{};item.mask=HDI_TEXT;item.pszText=title;item.cchTextMax=128;
        Header_GetItem(h,col,&item);
        cell.left+=px(col==0?12:5);cell.right-=px(col==3?4:11);
        literalText(dc,title,cell,g.small,Theme::muted,gridAlignment(col));
        if(col==0 && g.doc && cell.right-cell.left>px(120)) {
            auto old=SelectObject(dc,g.small);
            SIZE extent{};GetTextExtentPoint32W(dc,title,lstrlenW(title),&extent);SelectObject(dc,old);
            auto count=std::to_wstring(g.tab==6?g.backups.size():g.rows.size());
            cell.left+=extent.cx+px(7);
            const int width=typography::width(dc,g.small,count)+px(11);
            if(cell.right-cell.left>=width) {
                const int mid=(cell.top+cell.bottom)/2;
                RECT badge{cell.left,mid-px(9),cell.left+width,mid+px(9)};
                workspaceCard(dc,badge,Theme::select,Theme::select,8);
                literalText(dc,count.c_str(),badge,g.small,Theme::accentInk,DT_CENTER);
            }
        }
    }
}

void paintLanguageFace(HWND h,HDC dc) {
    RECT r{};GetClientRect(h,&r);
    paintWorkspaceChildBackdrop(dc,h);
    glass::surface(dc,r,Theme::input,px(12));
    if(GetFocus()==h){
        auto pen=CreatePen(PS_SOLID,std::max(1,px(2)),Theme::focus);
        auto oldPen=SelectObject(dc,pen),oldBrush=SelectObject(dc,GetStockObject(HOLLOW_BRUSH));
        RoundRect(dc,r.left+1,r.top+1,r.right-1,r.bottom-1,px(21),px(21));
        SelectObject(dc,oldPen);SelectObject(dc,oldBrush);DeleteObject(pen);
    }
    RECT tx=r;tx.left+=px(9);tx.right-=px(22);
    literalText(dc,textOf(h).c_str(),tx,g.font,Theme::text);
    int x=r.right-px(14),y=r.bottom/2;
    auto pen=CreatePen(PS_SOLID,std::max(1,px(1)),Theme::muted);auto old=SelectObject(dc,pen);
    MoveToEx(dc,x-px(4),y-px(2),nullptr);LineTo(dc,x,y+px(2));LineTo(dc,x+px(4),y-px(2));
    SelectObject(dc,old);DeleteObject(pen);
}

LRESULT CALLBACK languageFaceProc(HWND h,UINT m,WPARAM wp,LPARAM lp,UINT_PTR,DWORD_PTR) {
    if(m==WM_PAINT){PAINTSTRUCT ps{};auto dc=BeginPaint(h,&ps);paintLanguageFace(h,dc);EndPaint(h,&ps);return 0;}
    if(m==WM_PRINTCLIENT){paintLanguageFace(h,(HDC)wp);return 0;}
    auto result=DefSubclassProc(h,m,wp,lp);
    if(m==CB_SETCURSEL||m==WM_SETFOCUS||m==WM_KILLFOCUS)InvalidateRect(h,nullptr,FALSE);
    return result;
}

inline HWND workspaceTips{};

LRESULT CALLBACK detailProc(HWND h, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR, DWORD_PTR) {
    // A text change and a resize can arrive together during navigation. Re-evaluate
    // wrapping after the edit control has processed both.
    constexpr UINT updateScrollbar = WM_APP + 26;
    if (msg == WM_SETTEXT || msg == WM_SIZE || msg == WM_SETFONT) {
        auto result = DefSubclassProc(h, msg, wp, lp);
        if (!GetPropW(h,L"DetailLayoutPending")) {
            SetPropW(h,L"DetailLayoutPending",reinterpret_cast<HANDLE>(1));
            PostMessageW(h,updateScrollbar,0,0);
        }
        return result;
    }
    if (msg == updateScrollbar) {
        RemovePropW(h,L"DetailLayoutPending");
        RECT content{}; SendMessageW(h, EM_GETRECT, 0, reinterpret_cast<LPARAM>(&content));
        LONG lines = static_cast<LONG>(SendMessageW(h, EM_GETLINECOUNT, 0, 0));
        auto dc=GetDC(h);
        auto font=reinterpret_cast<HFONT>(SendMessageW(h,WM_GETFONT,0,0));
        auto old=SelectObject(dc,font);
        TEXTMETRICW metrics{};GetTextMetricsW(dc,&metrics);SelectObject(dc,old);ReleaseDC(h,dc);
        if(g.tab<5 && h==g.desc) {
            RECT bounds{};GetWindowRect(h,&bounds);
            MapWindowPoints(nullptr,g.win,reinterpret_cast<POINT*>(&bounds),2);
            const auto area=workspaceGeometry();
            const int inset=area.shortScreen?10:16;
            int room=std::max(px(12),px(area.bottom-inset)-static_cast<int>(bounds.top));
            int height=std::min(room,std::max(px(32),static_cast<int>(lines*metrics.tmHeight)+px(8)));
            if(bounds.bottom-bounds.top!=height) {
                SetWindowPos(h,nullptr,0,0,bounds.right-bounds.left,height,SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE);
                InvalidateRect(g.win,nullptr,FALSE);
                return 0;
            }
        }
        bool needed=GetWindowTextLengthW(h)>0 && lines*metrics.tmHeight > content.bottom-content.top;
        if (needed != ((GetWindowLongPtrW(h,GWL_STYLE)&WS_VSCROLL)!=0))
            ShowScrollBar(h,SB_VERT,needed);
        return 0;
    }
    return DefSubclassProc(h,msg,wp,lp);
}

void enableHints() {
    workspaceTips = CreateWindowExW(WS_EX_TOPMOST, TOOLTIPS_CLASSW, nullptr, WS_POPUP | TTS_ALWAYSTIP | TTS_NOPREFIX,
                                    CW_USEDEFAULT,CW_USEDEFAULT,CW_USEDEFAULT,CW_USEDEFAULT,g.win,nullptr,GetModuleHandleW(nullptr),nullptr);
    auto add = [&](HWND control) {
        TOOLINFOW t{}; t.cbSize = sizeof(t); t.hwnd = g.win; t.uFlags = TTF_IDISHWND | TTF_SUBCLASS;
        t.uId = reinterpret_cast<UINT_PTR>(control); t.lpszText = LPSTR_TEXTCALLBACKW;
        SendMessageW(workspaceTips, TTM_ADDTOOLW, 0, reinterpret_cast<LPARAM>(&t));
    };
    for (const auto& entry : g.controls) {
        wchar_t cls[16]{}; GetClassNameW(entry.second,cls,16);
        if (lstrcmpiW(cls,L"BUTTON")==0) add(entry.second);
    }
    for(HWND label : {g.path,g.meta,g.name,g.oldValue,g.comparison,g.notice}) add(label);
}
