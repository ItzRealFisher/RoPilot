#pragma once
#include <string>
inline const std::string UI_DASHBOARD = R"DASH(
;(() => {
    const grid = document.getElementById("accounts-grid");
    if (!grid) return;
    const send = data => window.chrome.webview.postMessage(JSON.stringify(data));
    const status = (message, error=true) => window.showStatus?.(message,error);
    const el = (tag, text, style) => {
        const node = document.createElement(tag);
        if (text) node.textContent = text;
        if (style) node.style.cssText = style;
        return node;
    };
    const controlStyle = "background:var(--bg-hover);color:var(--text-main);border:1px solid var(--border-color);border-radius:7px;padding:8px;min-width:0;font-size:13px";
    const btn = (label, fn) => {
        const b = el("button",label,"padding:7px 12px;white-space:nowrap;font-size:12px");
        b.type = "button"; b.className = "btn-launch";
        b.addEventListener("click", fn);
        return b;
    };
    const section = el("section",null,"background:var(--bg-card,var(--bg-hover));border:1px solid var(--border-color);border-radius:10px;margin:0 0 14px;padding:12px;flex-shrink:0;color:var(--text-main)");
    section.id="quick-launch-dashboard";
    const top = el("div",null,"display:flex;justify-content:space-between;gap:10px;align-items:center;flex-wrap:wrap;margin-bottom:8px");
    top.append(el("strong","Quick launch","font-size:15px"));
    const version = el("span","Checking GitHub for updates…","font-size:12px;color:var(--text-muted)");
    const check = btn("Check for updates",()=>{version.textContent="Checking GitHub…";send({action:"check_update"});});
    const install = btn("Install update",()=>send({action:"start_update"})); install.style.display="none";
    const versionControls = el("div",null,"display:flex;align-items:center;gap:7px;flex-wrap:wrap");
    const recheck = btn("Recheck sessions",()=>send({action:"recheck_sessions"}));
    versionControls.append(version,check,install,recheck);top.append(versionControls);
    const row = el("div",null,"display:flex;align-items:center;gap:8px;flex-wrap:wrap");
    const account = el("select",null,controlStyle+";flex:1;min-width:125px");account.setAttribute("aria-label","Account");
    const mode = el("select",null,controlStyle+";flex:1;min-width:125px");mode.setAttribute("aria-label","Launch method");
    for(const [value,label] of [["normal","Open Roblox"],["place","Join Place ID"],["private","Join private server"],["player","Join player"]]) {
        const option=el("option",label);option.value=value;mode.append(option);
    }
    const dest=el("input",null,controlStyle+";flex:2;min-width:150px");
    dest.autocomplete="off"; dest.spellcheck=false;
    const labelDest=()=>{dest.hidden=mode.value==="normal";dest.placeholder=({place:"Enter Place ID",private:"Roblox private server link",player:"Enter username"})[mode.value]||"";dest.setAttribute("aria-label",dest.placeholder||"Destination");save.style.display=mode.value==="player"?"":"none";};
    const selected=()=>typeof currentAccounts==="undefined"?null:currentAccounts.find(a=>String(a.UserId)===account.value);
    const hideIdentity=()=>!!document.getElementById("setting-hide-identity")?.checked;
    const mainName="ItzOnlyFisher";
    const eligible=a=>a.Status===0 && a.Username?.toLowerCase()!==mainName.toLowerCase();
    let signature="";
    const refresh = () => {
        const entries=typeof currentAccounts==="undefined"?[]:currentAccounts;
        const next=JSON.stringify(entries.map(a=>[String(a.UserId),hideIdentity()?"":a.Username]));
        if(next!==signature){
            signature=next; const prev=account.value; account.replaceChildren();
            const initial=el("option","Select account");initial.value="";account.append(initial);
            entries.forEach((a,i)=>{const opt=el("option",hideIdentity()?"Account "+(i+1):a.Username||"Account "+(i+1));opt.value=String(a.UserId);account.append(opt);});
            if(entries.some(a=>String(a.UserId)===prev))account.value=prev;
            else if(entries.length===1)account.value=String(entries[0].UserId);
        }
        const a=selected();
        launchButton.disabled=!a || [1,2,3,5].includes(a.Status);
        friends.disabled=!a;
        joinMain.disabled=!a || !eligible(a);
        const count=entries.filter(eligible).length;
        joinAllMain.disabled=count===0;
        joinMain.textContent=hideIdentity()?"Join main account":"Join "+mainName;
        joinAllMain.textContent=(hideIdentity()?"Join all to main account":"Join all to "+mainName)+" ("+count+")";
        launchButton.title=a&&[1,2,3,5].includes(a.Status)?"Stop the selected account before launching again.":"Launch selected account";
    };
    const validName=name=>/^[A-Za-z0-9_]{3,20}$/.test(name);
    const cleaned=()=>dest.value.trim().replace(/^@/,"");
    const launch=(target)=>{
        const a=selected();if(!a){status("Select an account first.");return;}
        if([1,2,3,5].includes(a.Status)){status("Stop the selected account before launching again.");return;}
        send({action:"launch",cookie:a.Cookie,lowestGraphics:!!a.LowestGraphics,antiAfk:!!a.AntiAFK,fflagOptimization:a.FFlagOptimization||"Default",...target});
    };
    const joinName=name=>{if(!validName(name)){status("Enter a valid Roblox username.");return;}launch({followUsername:name});};
    const launchButton=btn("Launch",()=>{
        const raw=dest.value.trim();
        switch(mode.value){
            case "normal":launch({});break;
            case "place":if(!/^[1-9][0-9]{0,18}$/.test(raw)){status("Enter a valid Place ID.");return;}launch({placeId:raw});break;
            case "private":try {
                const u=new URL(raw);
                if(u.protocol!=="https:"||!["www.roblox.com","roblox.com"].includes(u.hostname)||
                !(u.searchParams.has("privateServerLinkCode")||(u.pathname==="/share"&&u.searchParams.has("code"))))throw Error();
                launch({linkCode:raw});
            }catch(_){status("Enter a valid Roblox private server link.");}break;
            case "player":joinName(cleaned());break;
        }
    });
    const joinMain=btn("Join "+mainName,()=>joinName(mainName));
    const joinAllMain=btn("Join all to "+mainName,()=>send({action:"join_all_player",followUsername:mainName}));
    joinAllMain.title="Queue offline accounts only; skip the main account, invalid sessions and running clients.";
    const friends=btn("Friends",()=>{
        const a=selected();if(!a){status("Select an account first.");return;}
        if(typeof window.openUtilityModal!=="function"){status("Friends panel unavailable.");return;}
        window.openUtilityModal(a.Cookie,String(a.UserId),a.ThumbnailUrl||"",hideIdentity()?"Account":a.Username);
        document.querySelector('.utility-tab[data-tab="utility-social"]')?.click();
    });
    let favourites=[];
    const saveNames=names=>send({action:"save_favourites",names});
    const save=btn("Save favourite",()=>{
        const name=cleaned();
        if(!validName(name)){status("Enter a valid Roblox username.");return;}
        if(favourites.some(n=>n.toLowerCase()===name.toLowerCase()))return;
        if(favourites.length>=100){status("Favourite limit reached.");return;}
        saveNames([...favourites,name]);
    });
    const chips=el("div",null,"display:flex;align-items:center;gap:6px;flex-wrap:wrap;max-height:82px;overflow:auto;margin-top:8px");
    const renderFavourites=()=>{
        chips.replaceChildren(el("span","Favourites","font-size:12px;color:var(--text-muted);margin-right:4px"));
        if(!favourites.length)chips.append(el("span","Save a player username to quick-join later.","font-size:12px;color:var(--text-muted)"));
        for(const [i,name] of favourites.entries()){
            const item=el("div",null,"display:flex;align-items:center;gap:2px");
            item.append(btn(hideIdentity()?"Favourite "+(i+1):name,()=>joinName(name)),btn("Edit",()=>{
                const input=el("input",null,controlStyle+";width:120px");input.value=name;input.maxLength=20;
                item.replaceChildren(input,btn("Save",()=>{
                    const next=input.value.trim().replace(/^@/,"");
                    if(!validName(next)||favourites.some(n=>n!==name&&n.toLowerCase()===next.toLowerCase())){status("Enter a valid, unique username.");return;}
                    saveNames(favourites.map(n=>n===name?next:n));
                }),btn("Cancel",renderFavourites));input.focus();
            }),btn("×",()=>saveNames(favourites.filter(n=>n!==name))));
            chips.append(item);
        }
    };
    const oldFav=window.onQuickJoinFavourites;
    window.onQuickJoinFavourites = data => {
        if(typeof oldFav==="function")oldFav(data);
        favourites=Array.isArray(data)?data.filter(validName):[];
        renderFavourites();
    };
    const oldUpdate=window.onUpdateCheckResult;
    window.onUpdateCheckResult = info => {
        if(typeof oldUpdate==="function")oldUpdate(info);
        version.textContent="Current: "+info.current+" · "+(info.latest?"Latest: "+info.latest:"Update check failed (retry)");
        install.style.display=info.available?"":"none";
    };
    const oldFail=window.onUpdateFailed;
    window.onUpdateFailed=()=>{if(typeof oldFail==="function")oldFail();else status("Update failed.");version.textContent="Update failed — retry check.";install.style.display="none";};
    const oldRender=window.renderAccounts;
    window.renderAccounts=function(accounts){try{return oldRender?.(accounts);}finally{refresh();}};
    account.addEventListener("change",refresh);
    mode.addEventListener("change",()=>{dest.value="";labelDest();});
    dest.addEventListener("keydown",e=>{if(e.key==="Enter"&&!launchButton.disabled)launchButton.click();});
    document.getElementById("setting-hide-identity")?.addEventListener("change",()=>{refresh();renderFavourites();});
    row.append(account,mode,dest,launchButton,friends,save);
    const mainRow=el("div",null,"display:flex;align-items:center;gap:8px;flex-wrap:wrap;margin-top:8px");
    mainRow.append(joinMain,joinAllMain,el("span","Offline accounts only; existing Roblox windows stay open.","font-size:12px;color:var(--text-muted)"));
    section.append(top,row,mainRow,chips);grid.parentNode.insertBefore(section,grid);
    labelDest();refresh();renderFavourites();
    send({action:"get_favourites"});
})();
)DASH";
