#pragma once
#include "NRGame.h"
#include "Widgets/Layout/SScrollBox.h"

namespace NRDoyunNote
{
// Only this sheet takes E while open. A journal containing the sheet remains a journal.
inline bool Showing(const ANRGameMode& G)
{
    if(G.Page.IsEmpty() || G.Dead || G.Finished || G.Paused || G.bTitleActive ||
       G.CCTVView || G.ComplaintView || G.RulesView || G.PaperView || !G.Finale.Outcome.IsEmpty())return false;
    if(G.Shift.Day!=3 && !G.Finale.Active)return false;
    for(const TCHAR* Id:{TEXT("doyun_front"),TEXT("doyun_reverse")}){
        const FString* Text=G.Documents.Find(Id);
        if(Text && G.Page==*Text)return true;
    }
    return false;
}
inline void Open(ANRGameMode& G,bool Reverse)
{
    const TCHAR* Id=Reverse?TEXT("doyun_reverse"):TEXT("doyun_front");
    const auto* Text=G.Documents.Find(Id);
    if(!Text || Text->IsEmpty())return;
    G.CloseComplaintLog();
    G.CCTVView=G.RulesView=G.PaperView=false;
    G.Page=*Text;
    if(G.DocumentScroll)G.DocumentScroll->ScrollToStart();
    G.Evidence.Add(Id);
    G.Record(TEXT("read"),Id);
    if(G.Finale.Active)G.SaveCheckpoint();
}
inline bool Turn(ANRGameMode& G)
{
    if(!Showing(G))return false;
    Open(G,G.Page==G.Documents.FindRef(TEXT("doyun_front")));
    return true;
}
}

