#pragma once
#include <string>
inline const std::string UI_QUICK_JOIN = R"QJ(
;(() => {
    const send = (data) => window.chrome.webview.postMessage(JSON.stringify(data));
    let favourites = [];
    const social = document.getElementById("utility-social");
    const list = document.getElementById("social-list");
    if (!social || !list) return;
    const panel = document.createElement("div");
    panel.style.cssText = "padding:12px 16px;border-bottom:1px solid var(--border-color);flex-shrink:0";
    const controls = document.createElement("div");
    controls.style.cssText = "display:flex;gap:8px;align-items:center;flex-wrap:wrap";
    const field = document.createElement("input");
    field.placeholder = "Roblox username";
    field.maxLength = 21;
    field.style.cssText = "flex:1;min-width:110px;padding:8px;background:var(--bg-hover);color:var(--text-main);border:1px solid var(--border-color);border-radius:8px";
    const button = (label, action) => {
        const b = document.createElement("button");
        b.className = "btn-launch";
        b.textContent = label;
        b.style.cssText = "padding:6px 10px;font-size:12px;white-space:nowrap";
        b.addEventListener("click", e => { e.stopPropagation(); action(); });
        return b;
    };
    function launch(target) {
        const acc = currentAccounts.find(a => a.Cookie === currentUtilityCookie);
        if (!acc) { window.showStatus("Select an account first.", true); return; }
        if (acc.Status === 1 || acc.Status === 2 || acc.Status === 3) {
            window.showStatus("Stop the selected client before launching another destination.", true);
            return;
        }
        send({action:"launch",cookie:acc.Cookie,lowestGraphics:!!acc.LowestGraphics,
              fflagOptimization:acc.FFlagOptimization || "Default", ...target});
    }
    const readName = () => field.value.trim().replace(/^@/, "");
    const valid = name => /^[A-Za-z0-9_]{3,20}$/.test(name);
    function joinName(name) {
        if (!valid(name)) { window.showStatus("Enter a valid Roblox username.", true); return; }
        launch({followUsername:name});
    }
    function save(name) {
        if (!valid(name)) { window.showStatus("Enter a valid Roblox username.", true); return; }
        if (favourites.some(n => n.toLowerCase() === name.toLowerCase())) return;
        if (favourites.length >= 100) { window.showStatus("Favourite limit reached.", true); return; }
        send({action:"save_favourites",names:[...favourites,name]});
    }
    controls.append(field, button("Join player",()=>joinName(readName())), button("☆ Save",()=>save(readName())),
        button("Open Roblox",()=>launch({})));
    field.addEventListener("keydown",e=>{if(e.key==="Enter")joinName(readName())});
    const saved = document.createElement("div");
    saved.style.cssText = "display:flex;flex-wrap:wrap;gap:6px;margin-top:8px;max-height:88px;overflow:auto";
    panel.append(controls,saved);
    list.parentNode.insertBefore(panel,list);
    window.onQuickJoinFavourites = data => {
        favourites = Array.isArray(data) ? data.filter(valid) : [];
        saved.replaceChildren();
        for (const name of favourites) {
            const item = document.createElement("div");
            item.style.cssText = "display:flex;gap:2px";
            const join = button(name,()=>joinName(name));
            join.title = "Join "+name;
            const remove = button("×",()=>send({action:"save_favourites",names:favourites.filter(n=>n!==name)}));
            remove.title = "Remove favourite";
            item.append(join,remove); saved.append(item);
        }
    };
    const receive = window.onReceiveFriends;
    window.onReceiveFriends = (data,id) => {
        if (String(id) !== String(currentUtilityUserId)) return;
        receive(data);
    };
    const receiveError = window.onReceiveFriendsError;
    window.onReceiveFriendsError = id => {
        if (String(id) === String(currentUtilityUserId)) receiveError();
    };
    const originalRender = renderFriendsList;
    renderFriendsList = function() {
        originalRender();
        if (isBulkUnfriendMode) return;
        for (const f of friendsDataCache) {
            const item = document.getElementById("friend-item-"+f.id);
            if (!item) continue;
            const actions = document.createElement("div");
            actions.style.cssText = "display:flex;gap:4px;align-items:center;flex-shrink:0";
            actions.append(button("Join",()=>launch({followUserId:String(f.id)})),button("☆",()=>{
                if (valid(f.name || "")) save(f.name); else window.showStatus("Wait for the username to load.",true);
            }));
            const remove = item.querySelector(".btn-unfriend-single");
            if (remove) actions.append(remove);
            item.append(actions);
        }
    };
    const originalFetch = window.fetchFriends;
    window.fetchFriends = function() {
        // Always refresh on entering this account's social tab.
        friendsLoadedForUser = null;
        friendsDataCache = [];
        selectedFriendsForUnfriend.clear();
        if (isBulkUnfriendMode) window.cancelBulkUnfriend();
        send({action:"get_favourites"});
        originalFetch();
    };
    // The default single-account launch already has a no-destination path in the native launcher.
    const originalLaunch = window.launchAccount;
    window.launchAccount = function(cookie,username,btnElement,jobId) {
        const acc = currentAccounts.find(a=>a.Cookie===cookie);
        const group = acc && currentGroupConfigs && currentGroupConfigs[acc.Group];
        const globalPlace = document.getElementById("global-accounts-game-id")?.value.trim();
        const globalPrivate = document.getElementById("global-accounts-ps-link")?.value.trim();
        if (acc && !jobId && !acc.PlaceId && !acc.PrivateServerLink && !(group && (group.PlaceId || group.PrivateServerLink)) && !globalPlace && !globalPrivate) {
            send({action:"launch",cookie,lowestGraphics:!!acc.LowestGraphics,fflagOptimization:acc.FFlagOptimization || "Default"});
            return;
        }
        return originalLaunch(cookie,username,btnElement,jobId);
    };
})();
)QJ";
