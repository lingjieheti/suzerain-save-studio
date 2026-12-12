#pragma once

// Resource cards are native, keyboard-focusable controls. They use the same
// effective values as review and never modify the file or fabricate a cap.
struct ResourceCard {
    bool enabled=false, changed=false, linked=false, outside=false;
    std::wstring name, amount, shortcut, secondary, detail;
    std::optional<double> fraction;
};
ResourceCard resourceCard(int index){
    ResourceCard card;
    const auto* key=campaignMetricKeys()[index];
    const auto* field=g.doc?g.doc->find(key):nullptr;
    card.enabled=field && !field->is_bool;
    card.changed=pending().count(key);
    card.name=label(key);
    card.shortcut=L"Ctrl+"+std::to_wstring(index+1);
    card.amount=card.enabled?val(key):L"—";
    if(!card.enabled)return card;

    LensRange range;
    if(isRizia()){
        const auto& resource=riziaResources[index];
        const auto* cap=g.doc->find(resource.cap);
        const auto* turn=g.doc->find(resource.turnTotal);
        std::string limit=cap && !cap->is_bool?effective(resource.cap):"";
        try{
            const auto linked=linkedCapChanges();
            const auto found=linked.find(resource.cap);
            if(found!=linked.end()){limit=found->second;card.linked=true;}
        }catch(const std::exception&){/* Review handles cap conflicts. */}
        range={0,lensInteger(limit)};
        if(turn && !turn->is_bool)card.secondary=tr(L"每回合")+L" "+turnDelta(val(resource.turnTotal));
        if(range.max)card.detail=tr(L"上限 ")+wide(limit);
    }else{
        if(isNeutralLens())range=lensRange(key);
        else if(index<2)range=lensRange(index==0?"BaseGame.Sordland_HUDStat_GovernmentBudget":
                                               "BaseGame.Sordland_HUDStat_PersonalWealth");
        if(!range.reversed() && (range.min || range.max))card.detail=tr(L"范围")+L" "+lensRangeText(range);
        if(card.changed)card.secondary=tr(L"原值")+L" "+wide(field->value);
    }
    const auto amount=lensInteger(effective(key));
    if(amount && !range.reversed()){
        card.outside=(range.min && *amount<*range.min) || (range.max && *amount>*range.max);
        if(range.min && range.max && *range.max>*range.min){
            const double span=double(*range.max)-*range.min;
            card.fraction=std::clamp((double(*amount)-*range.min)/span,0.,1.);
        }
    }
    return card;
}

void updateResourceCards(){
    for(int i=0;i<3;++i){
        const auto card=resourceCard(i);
        const auto button=ctl(RESOURCE_FIRST+i);
        std::wstring title=card.name+L"  "+card.amount;
        if(!card.secondary.empty())title+=L"  ·  "+card.secondary;
        if(!card.detail.empty())title+=L"  ·  "+card.detail;
        if(card.enabled)title+=L"  ("+card.shortcut+L")";
        if(textOf(button)!=title)rawText(button,title);
        EnableWindow(button,card.enabled);
        InvalidateRect(button,nullptr,FALSE);
    }
}

bool focusResource(int index){
    if(g.tab>=5 || !g.doc || index<0 || index>=3)return false;
    const auto* key=campaignMetricKeys()[index];
    const auto* field=g.doc->find(key);
    if(!field || field->is_bool)return false;
    if(g.tab!=0 || g.selected!=key){
        if(!applyInput(false))return true; // Invalid drafts retain focus and selection.
        if(g.tab!=0)navigate(0);
        auto found=std::find(g.rows.begin(),g.rows.end(),key);
        if(found==g.rows.end()){
            // Clear only the filters hiding this resource. Other pages keep their state.
            if(!pending().count(key))g.pages[0].changedOnly=g.changedOnly=false;
            if(!g.pages[0].query.empty()){
                g.pages[0].query.clear();
                g.populating=true;rawText(g.search,L"");g.populating=false;
            }
            g.pages[0].preferred=key;
            refresh();
        }else{
            const int row=int(found-g.rows.begin());
            ListView_SetItemState(g.grid,row,LVIS_SELECTED|LVIS_FOCUSED,LVIS_SELECTED|LVIS_FOCUSED);
            ListView_EnsureVisible(g.grid,row,FALSE);
        }
    }
    if(g.selected==key){SetFocus(g.edit);SendMessageW(g.edit,EM_SETSEL,0,-1);}
    return true;
}

void drawResourceCard(const DRAWITEMSTRUCT& item){
    const int i=int(item.CtlID)-RESOURCE_FIRST;
    HDC dc=item.hDC;
    paintWorkspaceChildBackdrop(dc,item.hwndItem);
    const auto card=resourceCard(i);
    const bool active=g.selected==campaignMetricKeys()[i];
    const bool hot=card.enabled && GetPropW(item.hwndItem,L"RiziaHover");
    const bool pressed=(item.itemState&ODS_SELECTED)!=0;
    const bool focused=(item.itemState&ODS_FOCUS) && !(item.itemState&ODS_NOFOCUSRECT);
    constexpr COLORREF dark[]={RGB(231,191,137),RGB(199,177,234),RGB(145,211,195)};
    constexpr COLORREF light[]={RGB(128,77,33),RGB(104,72,139),RGB(39,104,93)};
    const auto ink=card.enabled?(Theme::dark()?dark[i]:light[i]):Theme::dim;
    const auto panel=glass::mix(Theme::panel,ink,pressed?.17:hot?.115:active?.078:.029);
    const auto edge=glass::mix(Theme::line,ink,active?.64:hot?.45:.12);
    const int w=MulDiv(item.rcItem.right,96,g.dpi),h=MulDiv(item.rcItem.bottom,96,g.dpi);
    const bool tall=h>=70;
    const int pad=tall && w>240?16:10;
    const int right=w-pad;
    workspaceCard(dc,item.rcItem,panel,edge,tall?15:12);
    if(active || focused){
        const int inset=focused?3:1;
        const auto ring=rect(inset,inset,w-2*inset,h-2*inset);
        const auto color=focused?Theme::focus:edge;
        workspaceCard(dc,ring,panel,color,tall?14:11);
    }

    using icons::Symbol;
    const Symbol iconsByCampaign[][3]={{Symbol::Inventory,Symbol::Wallet,Symbol::Economy},
                                        {Symbol::Coins,Symbol::Crown,Symbol::Bolt},
                                        {Symbol::Wallet,Symbol::Coins,Symbol::Pulse}};
    const int iconSize=tall?27:20,top=tall?10:5;
    const auto tile=active?ink:glass::mix(panel,ink,.13);
    workspaceCard(dc,rect(pad,top,iconSize,iconSize),tile,tile,tall?9:7);
    const int inset=tall?5:3;
    icons::draw(dc,iconsByCampaign[isNeutralLens()?2:isRizia()?1:0][i],
                px(pad+inset),px(top+inset),px(iconSize-2*inset),active?Theme::panel:ink);
    const auto measure=[&](HFONT font,const std::wstring& s){
        return MulDiv(typography::width(dc,font,s),96,g.dpi);
    };
    const int labelX=pad+iconSize+(tall?8:6);
    const auto titleFont=tall?g.emphasis:g.small;
    int end=right;
    int amountX=pad, amountW=right-pad;
    if(tall && card.enabled){
        const int keyW=measure(g.small,card.shortcut)+13;
        if(labelX+measure(titleFont,card.name)+keyW+11<=right){
            const auto keyBox=rect(right-keyW,top+3,keyW,21);
            workspaceCard(dc,keyBox,Theme::panel,glass::mix(panel,ink,.19),6);
            literalText(dc,card.shortcut.c_str(),keyBox,g.small,ink,DT_CENTER);
            end-=keyW+8;
        }
    }else if(!tall){
        amountW=std::min(std::max(25,measure(g.compactNumber,card.amount)+4),w/2-8);
        amountX=right-amountW;end=amountX-5;
    }
    literalText(dc,card.name.c_str(),rect(labelX,top,end-labelX,iconSize),titleFont,ink);

    const auto valueInk=card.outside?Theme::red:card.changed?ink:Theme::text;
    const std::wstring upper=card.secondary.empty()?card.detail:card.secondary;
    const std::wstring lower=card.secondary.empty()?L"":card.detail;
    if(tall && !upper.empty()){
        const int detailW=std::max(measure(g.small,upper),measure(g.small,lower))+4;
        amountW=std::clamp(right-pad-detailW-6,(right-pad)/3,right-pad);
    }
    HFONT amountFont=tall?g.large:g.compactNumber;
    if(measure(amountFont,card.amount)>amountW-2)amountFont=g.compactNumber;
    if(measure(amountFont,card.amount)>amountW-2)amountFont=g.tableNumber;
    literalText(dc,card.amount.c_str(),rect(amountX,tall?37:2,amountW,tall?42:26),
                amountFont,valueInk,tall?DT_LEFT:DT_RIGHT);
    const auto detailInk=card.outside?Theme::red:card.linked?ink:Theme::muted;
    if(tall){
        const int left=amountX+amountW+5;
        if(left<right){
            literalText(dc,upper.c_str(),rect(left,lower.empty()?47:38,right-left,20),
                        g.small,card.secondary.empty()?detailInk:Theme::muted,DT_RIGHT);
            literalText(dc,lower.c_str(),rect(left,58,right-left,20),g.small,detailInk,DT_RIGHT);
        }
    }else{
        const int split=lower.empty()?right:(w+pad)/2;
        literalText(dc,upper.c_str(),rect(pad,26,split-pad,19),g.small,card.secondary.empty()?detailInk:Theme::muted);
        if(!lower.empty())literalText(dc,lower.c_str(),rect(split,26,right-split,19),g.small,detailInk,DT_RIGHT);
    }
    if(card.fraction){
        const int y=tall?h-14:h-10;
        const auto track=glass::mix(panel,ink,.16);
        const auto bar=card.outside?Theme::red:glass::mix(panel,ink,.87);
        workspaceCard(dc,rect(pad,y,right-pad,4),track,track,2);
        const int fillWidth=int(std::lround((right-pad)* *card.fraction));
        if(fillWidth>0)workspaceCard(dc,rect(pad,y,fillWidth,4),bar,bar,2);
    }
}
