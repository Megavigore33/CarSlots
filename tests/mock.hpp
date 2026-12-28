#pragma once
#include <main.h>

struct Mock {
    void (*run)() = nullptr;
    void (*unload)() = nullptr;
    KeyboardHandler keyboard = nullptr;
    NativeWatcher watcher = nullptr;
    NativeWatcher shopWatcher = nullptr;
    unsigned menuGroups = 0, menuWrites = 0;
    bool inView = true, manualBack = false, connected = true, anotherMenu = false;
    unsigned padTaps = 0;
    WORD padButtons = 0;
    uint32_t hook = 0x000D00;
    int carsSold = 3;
    int64_t earnings = 20000;
    void* host = nullptr;
    void (*onWait)() = nullptr;
    uint32_t version = 1794606036, tile = 0;
    int lang = 1, charges = 0, refunds = 0, reads = 0;
    int64_t money = 25000;
    bool failPayment = false, failRefund = false;
    uint64_t icon = 0, swapped = 0;
    int dictionaries = 0;
    int tileSwap = 0, logoDraws = 0;
    uint64_t model = 0x4A107770FE63D53Aull;
    uint64_t requested = 0, spawned = 0;
    int spawns = 0, releases = 0, installed = 0;
    bool inCar = false, passenger = false, full = false, loaded = true, failSpawn = false;
    bool active = true, allowPhone = true, unreadable = false, refusedPart = false;
    bool visible = false, locked = false;
    bool blockX = false;
    int disabledX = 0;
    bool noGround = false, highProbeOnly = false, driver = false, rider = false, attached = false;
    bool inside = false, deleted = false, refuseDelete = false, owned = false, clean = false;
    bool originalGone = false, switched = false, faded = false;
    bool official = false, bike = false, wrongOwner = false, failChild = false, badChild = false;
    bool temporary = false, tempIcon = false, personalIcon = false, unknownLink = false;
    bool schafter = false, mission = false, frozen = false, collisionOff = false, refuseHide = false;
    unsigned lootRows = 2;
    bool missingType = false;
    int inventory = -1, items = 0, moves = 0, inventoryReads = 0, inventoryRequests = 0;
    bool playerInCopy = false, refuseRemoval = false;
    int probes = 0, occupied = 0, deleteCalls = 0, trackerRemovals = 0;
    uint32_t tracker = 0x3A402C7E, originalTracker = 0;
    uint32_t modPart = 0x104, stockExtra = 0;
    bool emptyParts = false, reorder = false;
    int picture = 0, thumb = -1, drawn = -1, requests = 0;
    char imagePath[128]{}, thumbKey[32]{};
    float ground = 30;
    Vector3 pos{};
    bool onWheels = false, airborne = true, waiting = false, collisionLoaded = true;
    float aboveGround = 0, grade = 0, firstProbe = 0, verticalSpeed = 0;
    int requestsForGround = 0, releasesOfPosition = 0, dynamic = 0, gravity = 0, wakes = 0, nudges = 0;
    float speed = 0;
    char message[512]{}, screen[4096]{};
};

VH_API Mock* mockState();
