#ifndef NOMINMAX
#define NOMINMAX
#endif
#include "FusionHud.h"
#include "FusionContours.h"
#include "ScaleformMenu.h"
#include <atomic>
#include <cstddef>
#include "F4SE/F4SE.h"
#include "RE/Fallout.h"
#include <windows.h>

namespace AIE::Fusion {
    namespace {
        // Read-only prefix of Fusion HUD's published, append-only C ABI v1.
        // No link/load dependency; never register a HUD/wheel/provider callback.
        // https://github.com/Bryant-21/fusion-hud-fo4/blob/main/include/fusionhud/Abi.h
        struct Icon { std::uint32_t size, set, grid, count; const Run* runs; std::int32_t pending; };
        struct HudApi {
            std::uint32_t size, version;
            void (*preceding[12])();
            std::uint32_t (*itemIconKey)(const void*,const void*,std::int32_t,char*,std::uint32_t);
            void (*itemIcon)(const char*,std::uint32_t,Icon*);
            std::uint64_t (*itemIconRevision)();
        };
        static_assert(offsetof(HudApi,itemIconKey)==104 && sizeof(HudApi)==128 && sizeof(Icon)==32 && sizeof(Run)==16);
        const HudApi* Hud() {
            static const HudApi* api=[]() -> const HudApi* {
                const auto dll=GetModuleHandleW(L"FusionHUD.dll");
                if (!dll) return nullptr;
                const auto get=reinterpret_cast<const HudApi*(*)()>(GetProcAddress(dll,"FUSIONHUD_GetApi"));
                const auto* h=get ? get() : nullptr;
                return h && h->version==1 && h->size>=sizeof(HudApi) &&
                    h->itemIconKey && h->itemIcon && h->itemIconRevision ? h : nullptr;
            }();
            return api;
        }
        // Same pause-only progress aid as Favorites 1.1.0, on its verified Framework
        // build only. No std containers cross the DLL boundary. Unknown builds use
        // their own scheduling or the normal timeout/fallback.
        struct PauseApi { bool (*rendering)(){}; void (*tick)(){}; };
        PauseApi ResolvePause() {
            const auto dll=GetModuleHandleW(L"FusionFramework.dll");
            if (!dll) return {};
            const auto base=reinterpret_cast<const unsigned char*>(dll);
            const auto dos=reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
            if (dos->e_magic!=IMAGE_DOS_SIGNATURE) return {};
            const auto pe=reinterpret_cast<const IMAGE_NT_HEADERS64*>(base+dos->e_lfanew);
            if (pe->Signature!=IMAGE_NT_SIGNATURE || pe->FileHeader.TimeDateStamp!=0x6B2CC93E ||
                pe->OptionalHeader.SizeOfImage!=0x813000) return {};
            return {reinterpret_cast<bool(*)()>(GetProcAddress(dll,"?Rendering@itemrender@fusionframework@@YA_NXZ")),
                    reinterpret_cast<void(*)()>(GetProcAddress(dll,"?Tick@itemrender@fusionframework@@YAXXZ"))};
        }
        std::string AidKey(RE::TESBoundObject* form) {
            if (!form->As<RE::AlchemyItem>()) return {};
            const auto* keys=form->As<RE::BGSKeywordForm>();
            const auto has=[&](const char* k){return keys && keys->HasKeywordString(k);};
            if (has("ObjectTypeStimpak")) return "fhu:item.type.stimpak|fhg:syringe";
            if (has("ObjectTypeAlcohol")) return "fhu:item.type.drink|fhg:glass";
            if (has("ObjectTypeWater")) return "fhu:item.type.drink|fhg:water";
            if (has("ObjectTypeNukaCola") || has("ObjectTypeCaffeinated") || has("ObjectTypeDrink")) return "fhu:item.type.drink|fhg:bottle";
            if (has("FruitOrVegetable")) return "fhu:item.type.food|fhg:leaf";
            if (has("ObjectTypeFood")) return "fhu:item.type.food|fhg:food";
            return {}; // don't present an unidentified aid item as a Stimpak
        }
    }
    bool HudSource::Available() const {return Hud()!=nullptr;}
    std::uint64_t HudSource::Revision() const {return Hud()->itemIconRevision();}
    std::string HudSource::Key(std::uint32_t id) const {
        auto* form=RE::TESForm::GetFormByID(id);
        auto* object=form ? form->As<RE::TESBoundObject>() : nullptr;
        if (!object) return {};
        char key[1024]{};
        const auto count=Hud()->itemIconKey(object,nullptr,1,key,sizeof(key));
        if (count>=sizeof(key)) return {};
        return count ? std::string(key,count) : AidKey(object);
    }
    bool HudSource::Read(const std::string& key,bool wantGeometry,std::string& picture) const {
        Icon r{sizeof(Icon)};
        const auto split=key.starts_with("fhu:") ? key.find('|') : std::string::npos;
        if (split==std::string::npos) Hud()->itemIcon(key.c_str(),64,&r);
        else {
            Hud()->itemIcon(key.substr(0,split).c_str(),64,&r);
            if (!r.count && !((r.set&2) && r.pending)) {r=Icon{sizeof(Icon)}; Hud()->itemIcon(key.c_str()+split+1,64,&r);}
        }
        if ((r.set&2) && r.pending) return false;
        // The span belongs to the provider until the next call. Copy into paths now.
        if (wantGeometry && (r.set&1) && r.grid==64 && r.runs && r.count && r.count<=4096) {
            picture=Contours({r.runs,r.count});
            if (picture.size()>180000) picture.clear();
        }
        return true;
    }
    void HudSource::Pump() const {
        // This menu always carries kPausesGame. Unlike Favorites, it does not
        // implement pause by assigning Main::freezeTime. Recheck our own menu
        // on the game thread so an outstanding task can never tick after close.
        static const auto api=ResolvePause();
        static std::atomic_bool queued{false};
        auto* tasks=F4SE::GetTaskInterface();
        if (!api.tick || !api.rendering || !tasks || !api.rendering() || queued.exchange(true)) return;
        tasks->AddTask([] {
            if (AIE::ScaleformUI::IsOpen() && api.rendering()) api.tick();
            queued.store(false);
        });
    }
}
