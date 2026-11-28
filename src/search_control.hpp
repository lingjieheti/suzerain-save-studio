#pragma once

inline void clearSearchField(HWND field) {
    SetFocus(field);
    SetWindowTextW(field,L"");
}

// An inset rim picks up light along its lower lip. The native edit and its
// surrounding well share one opaque surface, including during IME composition.
inline void paintSearchWell(HDC dc, RECT box, UINT dpi, bool focused) {
    const auto scale=[dpi](int n){return std::max(1,MulDiv(n,dpi,96));};
    const int height=box.bottom-box.top;
    if(height<=0 || box.right-box.left<height)return;
    const int lip=scale(focused?2:1);
    {
        using namespace Gdiplus;
        Graphics graphics(dc);
        graphics.SetPageUnit(UnitPixel);
        graphics.SetSmoothingMode(SmoothingModeAntiAlias);
        auto capsule=[&](const Brush& brush,int inset) {
            const int diameter=height-2*inset;
            GraphicsPath path;
            path.AddArc(box.left+inset,box.top+inset,diameter,diameter,90,180);
            path.AddArc(box.right-inset-diameter,box.top+inset,diameter,diameter,270,180);
            path.CloseFigure();
            graphics.FillPath(&brush,&path);
        };
        const bool lit=glass::enabled() && !focused;
        const auto edge=focused?Theme::focus:Theme::line;
        const auto top=lit?glass::mix(edge,Theme::sideMuted,.32):edge;
        const auto bottom=lit?glass::mix(Theme::input,RGB(255,255,255),Theme::dark()?.20:.78):edge;
        Color shade,light,base;
        shade.SetFromCOLORREF(top);
        light.SetFromCOLORREF(bottom);
        base.SetFromCOLORREF(Theme::input);
        LinearGradientBrush rim(Point(box.left,box.top),Point(box.left,box.bottom),shade,light);
        capsule(rim,0);
        SolidBrush face(base);
        capsule(face,lip);
    }
    const int iconSize=scale(17);
    icons::draw(dc,icons::Symbol::Search,box.left+scale(10),
                (box.top+box.bottom-iconSize)/2,iconSize,focused?Theme::accentInk:Theme::muted);
}

inline bool focusSearchWell(HWND field, const RECT& box, LPARAM position) {
    const POINT point{GET_X_LPARAM(position),GET_Y_LPARAM(position)};
    if(!PtInRect(&box,point))return false;
    SetFocus(field);
    return true;
}

// Both search fields expose a real, named button to Tab and accessibility tools.
inline void drawClearSearch(const DRAWITEMSTRUCT& item,UINT dpi) {
    const auto scale=[&](int n){return MulDiv(n,dpi,96);};
    const bool focused=(item.itemState&ODS_FOCUS) && !(item.itemState&ODS_NOFOCUSRECT);
    const bool active=(item.itemState&ODS_SELECTED) || GetPropW(item.hwndItem,L"RiziaHover");
    auto dc=item.hDC;
    const RECT box=item.rcItem;
    fill(dc,box,Theme::input);
    auto brush=CreateSolidBrush(active?Theme::select:Theme::input);
    auto ring=CreatePen(PS_SOLID,scale(1),focused?Theme::focus:active?Theme::select:Theme::input);
    auto oldBrush=SelectObject(dc,brush),oldPen=SelectObject(dc,ring);
    Ellipse(dc,box.left+scale(2),box.top+scale(2),box.right-scale(2),box.bottom-scale(2));
    auto stroke=CreatePen(PS_SOLID,std::max(1,scale(2)),active?Theme::accentInk:Theme::muted);
    SelectObject(dc,stroke);
    const int x=(box.left+box.right)/2,y=(box.top+box.bottom)/2,r=scale(4);
    MoveToEx(dc,x-r,y-r,nullptr);LineTo(dc,x+r+1,y+r+1);
    MoveToEx(dc,x-r,y+r,nullptr);LineTo(dc,x+r+1,y-r-1);
    SelectObject(dc,oldPen);SelectObject(dc,oldBrush);
    DeleteObject(stroke);DeleteObject(ring);DeleteObject(brush);
}

inline LRESULT CALLBACK searchFieldProc(HWND h,UINT m,WPARAM wp,LPARAM lp,UINT_PTR,DWORD_PTR data) {
    auto results=reinterpret_cast<HWND>(data);
    if(m==WM_IME_STARTCOMPOSITION)SetPropW(h,L"SearchComposition",reinterpret_cast<HANDLE>(1));
    if(m==WM_IME_ENDCOMPOSITION)RemovePropW(h,L"SearchComposition");
    const bool composing=GetPropW(h,L"SearchComposition")!=nullptr;
    const bool escape=wp==VK_ESCAPE && (composing || GetWindowTextLengthW(h)>0 || h==g.search);
    if(m==WM_GETDLGCODE && lp && (escape || wp==VK_DOWN))
        return DefSubclassProc(h,m,wp,lp)|DLGC_WANTMESSAGE;
    if(m==WM_KEYDOWN && !composing) {
        if(escape) {
            if(GetWindowTextLengthW(h)>0)clearSearchField(h);
            else SetFocus(results);
            return 0;
        }
        if(wp==VK_DOWN) {
            if(ListView_GetItemCount(results)>0)SetFocus(results);
            return 0;
        }
    }
    if(m==WM_CHAR && wp==VK_ESCAPE && !composing)return 0;
    if((m==WM_PAINT || m==WM_PRINTCLIENT) && !composing && GetWindowTextLengthW(h)==0) {
        PAINTSTRUCT ps{};
        auto dc=m==WM_PAINT?BeginPaint(h,&ps):reinterpret_cast<HDC>(wp);
        RECT bounds{},line{};
        GetClientRect(h,&bounds);SendMessageW(h,EM_GETRECT,0,(LPARAM)&line);
        fill(dc,bounds,Theme::input);
        wchar_t cue[192]{};
        SendMessageW(h,EM_GETCUEBANNER,(WPARAM)cue,192);
        auto font=reinterpret_cast<HFONT>(SendMessageW(h,WM_GETFONT,0,0));
        literalText(dc,cue,line,font,Theme::muted);
        if(h==g.search && GetFocus()!=h) {
            constexpr wchar_t keys[]=L"Ctrl+F";
            const int keyWidth=typography::width(dc,g.small,keys)+px(14);
            const int cueWidth=typography::width(dc,font,cue);
            RECT key{line.right-keyWidth-px(3),bounds.top+px(1),line.right-px(3),bounds.bottom-px(1)};
            if(key.left>=line.left+cueWidth+px(14)) {
                glass::tintSegment(dc,key,px(6),Theme::head,255);
                literalText(dc,keys,key,g.small,Theme::muted,DT_CENTER);
            }
        }
        if(m==WM_PAINT)EndPaint(h,&ps);
        return 0;
    }
    const auto result=DefSubclassProc(h,m,wp,lp);
    if(m==WM_SETTEXT || m==EM_SETCUEBANNER || m==WM_KILLFOCUS || m==WM_SETFOCUS || m==WM_IME_ENDCOMPOSITION)
        InvalidateRect(h,nullptr,FALSE);
    return result;
}

inline void configureSearchField(HWND field,HWND results,const wchar_t* hint) {
    SendMessageW(field,EM_SETLIMITTEXT,160,0);
    SendMessageW(field,EM_SETCUEBANNER,TRUE,(LPARAM)tr(hint).c_str());
    SetWindowSubclass(field,searchFieldProc,1,reinterpret_cast<DWORD_PTR>(results));
}
