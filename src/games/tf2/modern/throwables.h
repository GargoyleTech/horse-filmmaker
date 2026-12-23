#pragma once

// Included after weapon_runtime.h. The underlying weapon entity can be a
// pistol, SMG, shotgun, bat or lunchbox. Only the equipped definition matters.
namespace SfmTf
{
    float ThrowableSpeed(CTFPlayer *player, float speed);
#ifdef GAME_DLL
    int ThrowableHealth(CTFPlayer *player, int health);
    bool ThrowableHealthKit(CTFPlayer *player, bool healed);
    void ThrowableCleanse(CTFPlayer *player);
    bool ThrowableWet(CTFPlayer *player);
#endif

    namespace Throwables
    {
        enum class Kind
        {
            None, Jar, Milk, Gas, Cleaver, Baseball, Ornament, Bonk, Cola,
            // SDK lunchbox modes, in set_weapon_mode order.
            Sandwich, Chocolate, Steak, Robot, Festive, Ammo, Banana, Fishcake
        };

        enum Action { Idle, WindingUp, Recovering, Drinking, Bite1, Bite2, Bite3, Bite4, Finishing };
        inline bool Ball(Kind k) { return k == Kind::Baseball || k == Kind::Ornament; }
        inline bool Bar(Kind k) { return k == Kind::Chocolate || k == Kind::Fishcake; }
        inline bool Food(Kind k) { return k >= Kind::Sandwich; }
        inline bool Drink(Kind k) { return k == Kind::Bonk || k == Kind::Cola; }
        Kind Identify(const CTFWeaponBase *w);
        float Recharge(const CTFWeaponBase *w, Kind k);
        void Refill(CTFWeaponBase *w);
        void Spend(CTFWeaponBase *w, Kind k);

#ifdef GAME_DLL
        bool Launch(CTFPlayer *p, CTFWeaponBase *w, Kind k, const Vector &origin);
        bool DropFood(CTFPlayer *p, CTFWeaponBase *w, Kind k);
        void RestoreGas(CTFPlayer *p, CTFWeaponBase *w);
        void FinishBonk(CTFPlayer *p);
        void BeginDrink(CTFPlayer *p, Kind k);
        bool Phased(CTFPlayer *p);
        void Coat(CTFPlayer *p, CTFPlayer *owner, CTFWeaponBase *launcher, Kind k);
        void Bleed(CTFPlayer *p, CTFPlayer *owner, CTFWeaponBase *launcher);
        bool StopBleeding(CTFPlayer *p);
        void SplashEffect(CTFPlayer *p, Kind k);
        void Drips(CTFPlayer *p, Kind k, bool start);
#endif
    }
}
