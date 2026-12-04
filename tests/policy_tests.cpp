// Host checks for the combat-mind policy. The release mode defines NDEBUG, which would compile every assert below
// out and leave a test that always passes, so it is undefined here, in the file, where no build flag can undo it.
#undef NDEBUG
#include "Policy.h"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>

using namespace NCAI;

static Profile Grunt() { return { Doctrine::Bandit, 5.0F, 20.0F, 0.0F, 0.0F, false, false, false }; }
static Profile Chief() { return { Doctrine::Bandit, 25.0F, 70.0F, 3.0F, 0.0F, true, true, true }; }
static Profile Legend() { return { Doctrine::Military, 45.0F, 95.0F, 6.0F, 1.0F, true, true, true }; }

int main()
{
    // Tiering follows level, skill, rank and titles.
    assert(Think(Grunt(), {}).tier == Tier::Rabble);
    assert(Think(Chief(), {}).tier >= Tier::Veteran);
    assert(Think(Legend(), {}).tier == Tier::Elite);
    assert(Intellect(Chief()) > Intellect(Grunt()));

    // Rabble start shaky; elites keep composure.
    assert(Think(Grunt(), {}).confidenceShift < 0.0F);
    assert(Think(Legend(), {}).confidenceShift > 0.0F);

    // Rabble routs when friends fall and the leader dies; elites barely notice.
    Situation rout;
    rout.allies = 1;
    rout.foes = 4;
    rout.casualties = 3;
    rout.leaderDown = true;
    const float rabbleRout = Think(Grunt(), rout).confidenceShift;
    const float eliteRout = Think(Legend(), rout).confidenceShift;
    assert(rabbleRout <= -2.0F);
    assert(eliteRout > rabbleRout + 1.5F && eliteRout >= -1.0F);

    // A pack with a leader emboldens low tiers more than lone fighters.
    Situation pack;
    pack.allies = 4;
    pack.leaderNear = true;
    assert(Think(Grunt(), pack).confidenceShift > Think(Grunt(), {}).confidenceShift + 1.0F);

    // Group and situational switches really disable their inputs.
    Situation off = rout;
    off.groupAware = false;
    off.situational = false;
    assert(Think(Grunt(), off).confidenceShift == Think(Grunt(), {}).confidenceShift);

    // Fearless doctrines never drop below a bold floor, whatever the morale.
    Profile zombie = Grunt();
    zombie.doctrine = Doctrine::Undead;
    assert(Think(zombie, rout).confidenceShift >= 1.0F);

    // Last stand: veterans turn desperate below 25% and calm down above 50%; casters and rabble never rage.
    Situation hurt;
    hurt.health = 0.2F;
    assert(Think(Chief(), hurt).lastStand && Think(Chief(), hurt).confidenceShift >= 2.0F);
    Situation calming = hurt;
    calming.health = 0.4F;
    calming.lastStandActive = true;
    assert(Think(Chief(), calming).lastStand);
    calming.health = 0.55F;
    assert(!Think(Chief(), calming).lastStand);
    Profile mage = Chief();
    mage.doctrine = Doctrine::Caster;
    assert(!Think(mage, hurt).lastStand);
    assert(!Think(Grunt(), hurt).lastStand);

    // Low health erodes nerve more for rabble than for elites.
    Situation wounded;
    wounded.health = 0.1F;
    assert(Think(Grunt(), wounded).confidenceShift < Think(Grunt(), {}).confidenceShift);

    // For Honor wins: a weapon master is Elite even at low level, and never gets Dynamic Grip.
    Profile master = Grunt();
    master.master = true;
    assert(Think(master, {}).tier == Tier::Elite);
    assert(Think(master, {}).confidenceShift > Think(Grunt(), {}).confidenceShift);
    assert(!GripSchooled(Think(master, {}).tier, master.doctrine, master.master));
    assert(GripSchooled(Think(Legend(), {}).tier, Doctrine::Military, false));

    // A For Honor master is blocked from Dynamic Grip whether or not the grip option is on (3.0.3-3.0.5 released
    // the master's keyword again as soon as the option was off).
    assert(GripBlockWanted(false, Tier::Elite, Doctrine::Bandit, true));
    assert(GripBlockWanted(true, Tier::Elite, Doctrine::Bandit, true));
    // Option off: nobody else is blocked. Option on: only the unschooled and casters are.
    assert(!GripBlockWanted(false, Tier::Rabble, Doctrine::Bandit, false));
    assert(GripBlockWanted(true, Tier::Rabble, Doctrine::Bandit, false));
    assert(!GripBlockWanted(true, Tier::Trained, Doctrine::Bandit, false));
    assert(GripBlockWanted(true, Tier::Elite, Doctrine::Caster, false));

    // A temporary effect on top of the permanent value changes neither the authored base nor the wanted shift.
    {
        const float authored = 3.0F, applied = 1.0F, fear = -4.0F;
        const float permanent = authored + applied;           // what GetPermanentActorValue reports
        const float current = permanent + fear;               // what GetActorValue reports while feared
        assert(std::fabs(AuthoredBase(permanent, applied) - authored) < 1e-5F);
        assert(AuthoredBase(current, applied) < 0.0F);        // the old reading: a base that never existed
        const float base = AuthoredBase(permanent, applied);
        assert(std::fabs((ClampConfidence(base + 1.0F) - base) - applied) < 1e-5F);  // no extra write under fear
    }

    // Dynamic Grip is for schooled non-casters only.
    assert(!GripSchooled(Tier::Rabble, Doctrine::Bandit, false));
    assert(GripSchooled(Tier::Trained, Doctrine::Bandit, false));
    assert(!GripSchooled(Tier::Elite, Doctrine::Caster, false));

    // Pool slot is stable per NPC and uses both slots.
    assert(PoolSlot(0x10) != PoolSlot(0x20));
    assert(PoolSlot(0x1234) == PoolSlot(0x1234));

    // Non-finite and out-of-range inputs stay bounded and quantized.
    Profile bad = Grunt();
    bad.level = std::nanf("");
    bad.skill = -50.0F;
    Situation weird;
    weird.health = std::nanf("");
    weird.foeLevel = 1e9F;
    const Mind m = Think(bad, weird);
    assert(std::isfinite(m.intellect) && std::fabs(m.confidenceShift) <= 2.5F);
    assert(std::fmod(std::fabs(m.confidenceShift) * 4.0F, 1.0F) == 0.0F);

    // ---- modifier contract: signed application, reversal, idempotence, boundaries ----
    // v1 records came from builds that applied |delta| on the damage channel; they are not replayable.
    assert(!RestorableCoSave(kLegacyCoSaveVersion));
    assert(RestorableCoSave(kCoSaveVersion));
    assert(RestorableCoSave(kCoSaveVersion + 1));

    // A permanent shift moves the value one way, and its revert moves it back - signs must be opposite.
    {
        float authored = 2.0F;
        float applied = 0.0F;
        const float shift = -0.75F;
        // apply
        float current = authored + shift;
        applied = shift;
        // revert
        current += RevertDelta(applied);
        applied = 0.0F;
        assert(std::fabs(current - authored) < 1e-4F);
        assert(std::fabs(RevertDelta(-0.75F) - 0.75F) < 1e-6F);
    }

    // Positive and negative shifts move in opposite directions (the 3.0.1/3.0.2 bug applied both as a penalty).
    {
        const float authored = 2.0F;
        const float up = ClampConfidence(authored + 1.25F);   // 3.25
        const float down = ClampConfidence(authored - 1.25F); // 0.75
        assert(up > authored && down < authored);
    }

    // Reading the authored value back through our own delta and re-deciding the same shift must not add anything.
    {
        const float authored = 1.5F;
        float applied = -0.5F;
        const float current = authored + applied;
        const float base = AuthoredBase(current, applied);
        assert(std::fabs(base - authored) < 1e-5F);
        const float wanted = ClampConfidence(base - 0.5F) - base;
        assert(std::fabs(wanted - applied) < 1e-5F);  // same target: no further write
    }

    // Boundaries: a -2.5 shift on a low value stops at 0, a +2.5 shift on a high value stops at 4.
    {
        const float lowBase = 0.25F;
        const float lowWanted = ClampConfidence(lowBase - 2.5F) - lowBase;
        assert(std::fabs(lowWanted + 0.25F) < 1e-5F);
        const float highBase = 3.75F;
        const float highWanted = ClampConfidence(highBase + 2.5F) - highBase;
        assert(std::fabs(highWanted - 0.25F) < 1e-5F);
        assert(ClampConfidence(-1.0F) == 0.0F);
        assert(ClampConfidence(9.0F) == 4.0F);
    }

    // ---- grading state across worlds (the 3.0.4 sentinel bug in transition form) ----
    {
        GradeState st;
        assert(st.NeedsPass(0));          // first world of the process is generation 0 and must be graded
        st.Recorded(0);
        assert(!st.NeedsPass(0));         // same world: no second pass
        assert(st.NeedsPass(1));          // new world: grade again
        st.Reset();                       // styles restored (option off / world change)
        assert(st.NeedsPass(0));          // and retryable in the same world afterwards
    }
    {
        // A pass that could not run (missing styles plugin) records nothing, so it stays retryable.
        GradeState st;
        const bool ran = false;
        if (ran) st.Recorded(0);
        assert(st.NeedsPass(0));
        st.Recorded(0);
        assert(!st.NeedsPass(0));
        st.Recorded(0);                   // repeated record is harmless
        assert(!st.NeedsPass(0));
        assert(st.NeedsPass(2));          // save A -> save B
        st.Recorded(2);
        assert(!st.NeedsPass(2));
        assert(st.NeedsPass(1));          // back to save A's world still needs its own pass
    }

    // ---- Dynamic Grip ownership ledger ----
    {
        // A For Honor master that already carried the keyword: nothing of ours to remove, ledger still ends clean.
        GripLedger g;
        assert(g.ReleaseAll().empty());
        assert(g.blocked.empty());
        // Repeat release on an already-clean ledger does nothing harmful.
        assert(g.ReleaseAll().empty());
    }
    {
        GripLedger g;
        g.Block(10);
        g.Block(20);
        assert(g.OwnedByUs(10));
        const auto owned = g.ReleaseAll();
        assert(owned.size() == 2);
        assert(g.blocked.empty() && !g.OwnedByUs(10));
        assert(g.ReleaseAll().empty());
    }
    {
        // One base ours, another only seen as a master: release returns only ours and clears the ledger.
        GripLedger g;
        g.Block(0xAAA);
        const auto owned = g.ReleaseAll();
        assert(owned.size() == 1 && owned[0] == 0xAAA);
        assert(g.blocked.empty());
    }
    {
        // Taking a keyword back one base at a time (keyword was taken off by another mod) keeps the ledger honest.
        GripLedger g;
        g.Block(5);
        assert(g.TakeBack(5));
        assert(!g.TakeBack(5));
        assert(!g.OwnedByUs(5));
        assert(g.ReleaseAll().empty());
    }
    // A keyword is ours to remove only when we added it and it is still present.
    assert(OwnsKeyword(true, true));
    assert(!OwnsKeyword(true, false));   // another mod or the console removed it
    assert(!OwnsKeyword(false, true));   // a foreign keyword we never added

    // ---- fleeing: the 3.0.8 rules (vanilla bandits are Foolhardy, so any flight is ours) ----
    {
        // A pack breaks: leader down or a losing crowd, with someone to run with. Never a lone survivor.
        Situation leaderFell;
        leaderFell.allies = 1;
        leaderFell.leaderDown = true;
        const Mind broken = Think(Grunt(), leaderFell);
        assert(broken.routed && broken.confidenceShift == -2.5F);

        Situation losing;
        losing.allies = 1;
        losing.casualties = 2;
        assert(Think(Grunt(), losing).routed);
        losing.allies = 2;                          // as many friends left as fell: still holding
        assert(!Think(Grunt(), losing).routed);

        Situation alone;
        alone.casualties = 3;
        alone.leaderDown = true;
        assert(!Think(Grunt(), alone).routed);      // nobody left to run with

        leaderFell.groupAware = false;
        assert(!Think(Grunt(), leaderFell).routed); // the Group Morale switch really switches it off

        // Only untrained fighters rout; soldiers, veterans, leaders, masters and the fearless hold.
        Situation breaking;
        breaking.allies = 1;
        breaking.leaderDown = true;
        assert(!Think(Chief(), breaking).routed && !Think(Legend(), breaking).routed);
        Profile soldier = Grunt();
        soldier.level = 12.0F;
        soldier.skill = 40.0F;
        assert(Think(soldier, breaking).tier >= Tier::Trained && !Think(soldier, breaking).routed);
        Profile ghoul = Grunt();
        ghoul.doctrine = Doctrine::Undead;
        assert(!Think(ghoul, breaking).routed);
        Profile fh = Grunt();
        fh.master = true;
        assert(!Think(fh, breaking).routed);
    }
    {
        // Floors. A Foolhardy bandit (4) under every kind of pressure stays at 4 unless its pack routs.
        const float worst = -2.5F;
        assert(WantedConfidence(4.0F, worst, false, Fleeing::Never) == 4.0F);
        assert(WantedConfidence(4.0F, worst, false, Fleeing::Rare) == 4.0F);
        assert(WantedConfidence(4.0F, worst, true, Fleeing::Never) == 4.0F);
        assert(WantedConfidence(4.0F, worst, true, Fleeing::Rare) == 2.0F);    // Average: avoids higher-level foes
        assert(WantedConfidence(4.0F, worst, false, Fleeing::Often) == 3.0F);  // Brave
        assert(WantedConfidence(4.0F, worst, true, Fleeing::Often) == 1.5F);   // 4 - 2.5, above the Cautious floor
        assert(WantedConfidence(4.0F, -3.5F, true, Fleeing::Often) == 1.0F);   // Cautious floor
        // An authored value below the floor is left alone: nothing here makes a coward braver by accident.
        assert(WantedConfidence(2.0F, worst, true, Fleeing::Rare) == 2.0F);
        assert(WantedConfidence(1.0F, worst, true, Fleeing::Often) == 1.0F);
        assert(WantedConfidence(0.0F, worst, false, Fleeing::Often) == 0.0F);
        // Positive shifts are never held back by the floors.
        assert(WantedConfidence(2.0F, 1.25F, false, Fleeing::Never) == 3.25F);
        assert(WantedConfidence(3.5F, 2.0F, false, Fleeing::Rare) == 4.0F);
        // No input can push the result outside 0..4 or below the authored value's floor.
        for (const float base : { 0.0F, 0.5F, 1.0F, 2.0F, 3.0F, 3.75F, 4.0F }) {
            for (const float shift : { -2.5F, -1.0F, 0.0F, 1.0F, 2.5F }) {
                for (const bool routed : { false, true }) {
                    for (const Fleeing mode : { Fleeing::Never, Fleeing::Rare, Fleeing::Often }) {
                        const float got = WantedConfidence(base, shift, routed, mode);
                        assert(got >= 0.0F && got <= 4.0F);
                        if (shift <= 0.0F) assert(got <= base || base > 4.0F);   // a negative shift never raises it
                        if (shift >= 0.0F) assert(got >= base);                  // a positive one never lowers it
                    }
                }
            }
        }
        // A rout that ends releases the shift: once the conditions fade the wanted value is the authored one again.
        assert(WantedConfidence(4.0F, 0.0F, false, Fleeing::Rare) - 4.0F == 0.0F);
    }
    {
        // The promise to players, swept over a wide grid of fighters and fights instead of a few hand-picked cases:
        // with the default setting an enemy's Confidence only ever drops when its pack is routing, and even then it
        // stops at Average. Without a rout nothing in the policy can lower it at all.
        unsigned fights = 0, routs = 0;
        for (const Doctrine doctrine : { Doctrine::Neutral, Doctrine::Military, Doctrine::Bandit, Doctrine::Forsworn,
                 Doctrine::Thalmor, Doctrine::Vampire, Doctrine::Daedra, Doctrine::Undead, Doctrine::Caster }) {
            for (const float level : { 1.0F, 5.0F, 12.0F, 25.0F, 45.0F }) {
                for (const float skill : { 0.0F, 25.0F, 60.0F, 95.0F }) {
                    for (const bool perkHolder : { false, true }) {
                        for (const float health : { 1.0F, 0.6F, 0.3F, 0.05F }) {
                            for (const unsigned allies : { 0U, 1U, 3U }) {
                                for (const unsigned foes : { 1U, 3U, 8U }) {
                                    for (const unsigned casualties : { 0U, 2U, 4U }) {
                                        for (const bool leaderDown : { false, true }) {
                                            for (const float foeLevel : { 1.0F, 30.0F, 90.0F }) {
                                                Profile p;
                                                p.doctrine = doctrine;
                                                p.level = level;
                                                p.skill = skill;
                                                p.master = perkHolder;
                                                Situation s;
                                                s.health = health;
                                                s.allies = allies;
                                                s.foes = foes;
                                                s.casualties = casualties;
                                                s.leaderDown = leaderDown;
                                                s.foeLevel = foeLevel;
                                                const Mind verdict = Think(p, s);
                                                ++fights;
                                                for (const float base : { 2.0F, 3.0F, 4.0F }) {
                                                    const float rare = WantedConfidence(base, verdict.confidenceShift, verdict.routed, Fleeing::Rare);
                                                    const float never = WantedConfidence(base, verdict.confidenceShift, verdict.routed, Fleeing::Never);
                                                    assert(never >= base);                       // Never: nothing ever lowers it
                                                    assert(verdict.routed || rare >= base);            // Rare: not without a rout
                                                    assert(rare >= 2.0F);                        // Rare: never below Average
                                                    if (verdict.routed) {
                                                        assert(verdict.tier == Tier::Rabble && allies > 0 && !perkHolder);
                                                        assert(!Fearless(doctrine));
                                                    }
                                                }
                                                routs += verdict.routed ? 1U : 0U;
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
        assert(fights > 100000 && routs > 0 && routs < fights / 4);   // a rout exists, and it is the exception
        std::printf("fleeing sweep: %u fights, %u routed\n", fights, routs);
    }
    {
        assert(ParseFleeing("never") == Fleeing::Never && ParseFleeing("0") == Fleeing::Never);
        assert(ParseFleeing("rare") == Fleeing::Rare && ParseFleeing("1") == Fleeing::Rare);
        assert(ParseFleeing("often") == Fleeing::Often && ParseFleeing("2") == Fleeing::Often);
        assert(!ParseFleeing("sometimes") && !ParseFleeing(""));
    }

    // ---- 3.0.9: creatures, race doctrine, leaders holding the line, titles, hit filter ----
    {
        // Race data: Draugr and skeletons are undead creatures, Dwarven constructs are their own kind, atronachs are
        // daedric creatures; none of them knows fear, whatever faction they are in.
        RaceTraits skeleton{ false, true, false, false, false };
        RaceTraits sphere{ false, false, false, true, false };
        RaceTraits atronach{ false, false, true, false, false };
        RaceTraits nordVampire{ true, true, false, false, true };
        RaceTraits dremora{ true, false, true, false, false };
        RaceTraits falmer{ false, false, false, false, false };
        RaceTraits nord{};
        assert(RaceDoctrine(Doctrine::Neutral, skeleton) == Doctrine::Undead);
        assert(RaceDoctrine(Doctrine::Caster, skeleton) == Doctrine::Undead);
        assert(RaceDoctrine(Doctrine::Neutral, sphere) == Doctrine::Construct && Fearless(Doctrine::Construct));
        assert(RaceDoctrine(Doctrine::Neutral, atronach) == Doctrine::Daedra);
        assert(RaceDoctrine(Doctrine::Neutral, nordVampire) == Doctrine::Vampire);     // a vampire is not a skeleton
        assert(RaceDoctrine(Doctrine::Bandit, nordVampire) == Doctrine::Bandit);       // a known faction wins
        assert(RaceDoctrine(Doctrine::Neutral, dremora) == Doctrine::Daedra);
        assert(RaceDoctrine(Doctrine::Military, dremora) == Doctrine::Military);
        assert(RaceDoctrine(Doctrine::Bandit, falmer) == Doctrine::Bandit);
        assert(RaceDoctrine(Doctrine::Bandit, nord) == Doctrine::Bandit);

        Situation broke;
        broke.allies = 1;
        broke.leaderDown = true;
        Profile undeadGrunt = Grunt();
        undeadGrunt.doctrine = RaceDoctrine(Doctrine::Neutral, skeleton);
        undeadGrunt.person = false;
        assert(!Think(undeadGrunt, broke).routed && Think(undeadGrunt, broke).confidenceShift >= 1.0F);
        Profile creature = Grunt();
        creature.person = false;                                  // Falmer, giants, spriggans: no rout
        assert(!Think(creature, broke).routed);
        assert(Think(Grunt(), broke).routed);                     // the same fight breaks a band of people

        // A leader still standing beside them holds a losing band; once the leader falls, it breaks.
        Situation losing;
        losing.allies = 1;
        losing.casualties = 3;
        assert(Think(Grunt(), losing).routed);
        losing.leaderNear = true;
        assert(!Think(Grunt(), losing).routed);
        losing.leaderDown = true;                                 // a second, stronger friend fell
        assert(Think(Grunt(), losing).routed);
    }
    {
        assert(HasTitle("Bandit Chief") && HasTitle("Orc Chieftain") && HasTitle("Jarl Balgruuf the Greater"));
        assert(HasTitle("Captain Aldis") && HasTitle("Master Vampire") && HasTitle("Bandit Leader"));
        assert(HasTitle("Lord Harkon") && HasTitle("King-Slayer"));       // a hyphen is a word boundary
        assert(!HasTitle("Viking") && !HasTitle("Kingsley") && !HasTitle("Lordly Merchant") && !HasTitle("Bossy"));
        assert(!HasTitle("Bandit Marauder") && !HasTitle("") && !HasTitle("Masterwork Smith"));
    }
    {
        IdMirror<4> mirror;
        assert(!mirror.Contains(0x14) && !mirror.Add(0));
        assert(mirror.Add(0x14) && mirror.Contains(0x14));
        assert(mirror.Add(0x14));                                 // a second add is a no-op, not a second slot
        assert(mirror.Add(0x15) && mirror.Add(0x16) && mirror.Add(0x17));
        assert(!mirror.Add(0x18) && !mirror.Contains(0x18));      // full: refused, and says so
        mirror.Remove(0x15);
        assert(!mirror.Contains(0x15) && mirror.Add(0x18) && mirror.Contains(0x18));
        mirror.Clear();
        assert(!mirror.Contains(0x14) && !mirror.Contains(0x18));
        mirror.Remove(0x99);                                      // removing a stranger is harmless
    }

    // ---- 3.1.0: For Honor's real gate, and a rout that is decided once ----
    {
        // The perk alone is a candidate. For Honor plays its movesets only on named uniques and on level 50+.
        assert(!ForHonorMaster(true, false, 20.0F));       // a level-20 Bandit Chief with the perk: ordinary animations
        assert(ForHonorMaster(true, false, 50.0F));
        assert(ForHonorMaster(true, true, 12.0F));         // a named unique of any level
        assert(!ForHonorMaster(false, true, 80.0F));       // no perk, no master, whoever it is
        assert(ForHonorMaster(true, false, 35.0F, 30.0F) && !ForHonorMaster(true, false, 35.0F, 60.0F));  // the setting moves the gate
        // So a low-level perk holder is no longer shielded from Dynamic Grip for a moveset it never plays.
        assert(!GripBlockWanted(false, Tier::Veteran, Doctrine::Bandit, ForHonorMaster(true, false, 20.0F)));
        assert(GripBlockWanted(false, Tier::Veteran, Doctrine::Bandit, ForHonorMaster(true, false, 55.0F)));
    }
    {
        // The reported fight: a chief dies, three untrained bandits break. Fighters that run lose sight of each
        // other after a few seconds ("nobody beside me"), and regroup a few seconds after they stop running. The
        // leader's death counts for 25 s. Re-evaluated once a second, like hits from a cloak spell.
        const auto fight = [](bool latched) {
            RoutLatch latch;
            unsigned flips = 0, routedSeconds = 0;
            bool was = false;
            int scattered = 0;                              // seconds spent running (+) or standing (-)
            unsigned allies = 2;
            for (int second = 0; second < 90; ++second) {
                const float now = static_cast<float>(second);
                Situation s;
                s.allies = allies;
                s.leaderDown = second < 25;
                if (latched) {
                    s.routHeld = latch.Held(now);
                    s.routLocked = latch.Locked(now);
                }
                const Mind mind = Think(Grunt(), s);
                if (latched) latch.Record(mind.routed, now);
                if (mind.routed != was) ++flips;
                was = mind.routed;
                routedSeconds += mind.routed ? 1U : 0U;
                scattered = mind.routed ? std::max(scattered, 0) + 1 : std::min(scattered, 0) - 1;
                if (scattered >= 3) allies = 0;             // ran far enough apart
                if (scattered <= -3) allies = 2;            // back together
            }
            std::printf("rout sequence (%s): %u flips, %u s routed\n", latched ? "latched" : "3.0.9 rule", flips, routedSeconds);
            return flips;
        };
        assert(fight(false) >= 6);                          // the bug: break, return, break again, over and over
        assert(fight(true) == 2);                           // the fix: they break once and rally once

        // The latch itself: committed while held, promised while locked, and a new death ends the promise.
        RoutLatch latch;
        assert(!latch.Held(0.0F) && !latch.Locked(0.0F));
        latch.Record(true, 10.0F);
        assert(latch.Held(10.0F) && latch.Held(21.9F) && !latch.Held(22.0F) && !latch.Locked(15.0F));
        latch.Record(true, 22.0F);                          // still breaking when the hold ran out: it runs on
        assert(latch.Held(30.0F));
        latch.Record(false, 34.0F);                         // rallied
        assert(!latch.Held(34.0F) && latch.Locked(34.0F) && latch.Locked(63.9F) && !latch.Locked(64.0F));
        latch.NewLoss();
        assert(!latch.Locked(35.0F));
        latch.Reset();
        assert(!latch.routed && !latch.Held(0.0F) && !latch.Locked(0.0F));

        // In Think(): held keeps a lone runner running, locked keeps a rallied one fighting, and neither can make
        // a fighter rout that never may (trained, fearless, creature, Group Morale off).
        Situation held;
        held.routHeld = true;                               // allies == 0: without the latch nobody routs alone
        assert(Think(Grunt(), held).routed && Think(Grunt(), held).confidenceShift == -2.5F);
        assert(!Think(Chief(), held).routed);
        Profile ghoul = Grunt();
        ghoul.doctrine = Doctrine::Undead;
        assert(!Think(ghoul, held).routed);
        Profile beast = Grunt();
        beast.person = false;
        assert(!Think(beast, held).routed);
        held.groupAware = false;
        assert(!Think(Grunt(), held).routed);
        Situation locked;
        locked.allies = 1;
        locked.leaderDown = true;
        assert(Think(Grunt(), locked).routed);
        locked.routLocked = true;
        assert(!Think(Grunt(), locked).routed);
        // Whatever the latch says, the default setting still never takes Confidence below Average.
        assert(WantedConfidence(4.0F, Think(Grunt(), held).confidenceShift, true, Fleeing::Rare) >= 2.0F);
    }
    {
        RaceTraits wolf{ false, false, false, false, false, true };
        assert(wolf.animal && !RaceTraits{}.animal);
    }

#ifdef NCAI_SELFTEST_FAIL
    assert(false && "self-test: assertions are live");
#endif
    std::puts("policy_tests passed");
    return 0;
}
