# Original binary findings (Pass 1)

Source: com.bigbluebubble.Fling-a-Thing-iOS3.0-(Clutch-2.0.4).ipa, bundle version 1.0. Original executable SHA-256: 6615b0a996171cac1db2321ed931f765cf8c19b32e0c362cda4775693075ac6e.

Universal ARM Mach-O: ARMv6 at 4096 (4643584 bytes); ARMv7 at 4648960 (4695984 bytes). RTTI names and source-path strings survive, but most game method symbols are stripped; these are not recovered source definitions.

## Hydra

- HydraGameAppDelegate, HydraGameViewController, sys::EngineIphone, sys::EngineBase.
- Source paths under Suckies_New/game/iPhone/HydraGame and Suckies_New/physics/iPhone/HydraPhysics.
- Box2D sources include b2World, b2Fixture, b2TOISolver and b2DynamicTree. RTTI: physics::PhysicsMan, PhysicsGameObject, PhysicsObjectRoot, PhysicsObjectShape, PhysicsManContactListener, PhysicsManDestructionListener.
- sys::msg::MsgPhysicsUpdated, MsgPhysicsCollision, MsgPhysicsCollisionBegin, MsgPhysicsCollisionEnd.
- sys::res::ResourceLoader::ObjectType::PhysicsState, PhysicsObject, PhysicsObjectBox, PhysicsObjectPoly, PhysicsObjectCircle.
- sys::menu_redux::MenuReduxContext, MenuAEComponent, MenuAnimSpriteComponent, MenuInterpolatorComponent. Original menus embed lua_sys calls; SWIG-generated luabind_generated.cpp path survives.
- HGEParticleManager, FS::ReaderFile, FS::ReaderBuffer, store::StoreIphone, network::CURLManager, HydraOpenFeint, HydraTwitter.
- HydraLegacy already has resource shape descriptors and common asset APIs, but its CMake source list does not expose a full PhysicsMan/Box2D runtime. A future shared-engine pass should reconstruct those rather than substitute game-specific fake physics permanently.

## Game RTTI

game::GameplayContext, FeedingContext, Entity, PlayerEntity, FeedingEntity, CollectableEntity, StaticEntity, BackgroundEntity, ObjectPool, ShardEntity, SparkEntity, PlusOneEntity, LevelLabelEntity, NotificationEntity.

Message names: MsgBoostPlayer, MsgBouncePlayer, MsgMagnitizePlayer (original spelling), MsgSetPlayerOnFire, MsgBubbleCollected, MsgFruitCollected, MsgIncrementShots, MsgPlayerLanded, MsgKillPlayerVelocity, MsgLoadSuckiesLevel, MsgLoadFeedingGround, MsgScrollBackground, MsgUpdateHudShots, MsgUpdateHudHunger, MsgUpdateHudCurrency, MsgResetGame.

## Data

412 files: 175 PNG, 71 XML, 67 WAV, 40 BIN, 19 PSI, 15 FONT, 9 ALPHABET, 7 UTF8, 5 MP3, 4 PVR. Original data directories: audio, font, gfx, menu_templates, menus, particles, text, xml_bin, xml_resources.

level0.bin begins with little-endian length (including NUL) and 4-byte aligned paths: audio/music/music, gfx/suckies_BG00_tallsheet, gfx/suckies_BG00_seams, gfx/stars_tile00. Further record fields remain unknown. levelData.bin contains little-endian integers and floats; layout not yet established. store_def.bin starts with a length-prefixed store identifier and currency records. movingtitle.bin contains image paths and animation data.

Original localization establishes 10 starting shots (upgrades add up to 5); five characters Flutter, Dongle, Thethoor, Flappy, Shrubb; three worlds The Tall Tree, The Underneath, The Shard Mountains. Tutorial strings establish free climbing shots, magnet, bounce, egg babies, bells, fruit and arrows. Feeding consumes fruit and earns stars. These features are evidence, not claims of implementation.
