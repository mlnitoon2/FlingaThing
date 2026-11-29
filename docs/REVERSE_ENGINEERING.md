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

## Binary sprite frame tables

Twenty-one files match this exact layout through EOF: u32 little-endian group count, then per group u32 0/1 flag (semantics still unverified), u32 frame count, and frame records of five float32 values (duration, left, top, right, bottom). The player table has 11 groups and 712 bytes; its first group has four 150x150 cells at 0.1 seconds each. Other matching files: anitut_anim, bell_anim, boost_powerup_anim, boost_powerup_anim_left, boost_powerup_anim_right, char_anim, climb_anim, egg_anim, fire_effect_anim, fire_powerup_anim, flying_anim, fruit_anim, hunger_meter, lightning_anim, logo_anim, lose_anim_2, magnet_anim, monster_anim, plus_one_anim, star_anim (21 total including player). The native parser preserves the flag without assuming its meaning. The Android preview plays group zero as a temporary animation until original player state-to-group mapping is recovered.

## Pass 2: original menu assets

There are 40 XML menus and 13 XML templates, not compiled menu trees. Two menus explicitly reference AE BIN files: suckies_title_screen -> movingtitle.bin, bbb_splash_menu -> bbb_splash.bin. Nine AE composition files parse structurally as Rev0 through EOF (movingtitle, bbb_splash, loading_animation, intro_anim, outro_anim, flutes_anim, level_complete_dance, logo_anim_horizontal, logo_anim_vertical). movingtitle has 7 images, 1 composition, 7 layers and a 5.0050049-second loop. The Android preview now evaluates the actual composition through Hydra's CompositionPose and draws its image layers; its visual parity is not device verified.

xml_resources/suckies_animation.xml contains 44 named animations under Project/Animations. BUTTON_PLAY resolves to text_button_play.png and text_button_play_b.png, with 0.30-second frame durations. The localized English image is gfx/textSpritesTemp_en.png; the XML atlas is xml_resources/textSpritesAnim.xml. HydraLegacy now supports the nested catalog and filename suffixes, explicit atlas registration and image overrides, and the shared packed sprite BIN parser. Full original Lua menu hosting and automatic per-frame timing for named animations remain work in progress.

## Pass 3

HydraLegacy adds explicit lua_sys game callbacks and support for TextureAtlas/SubTexture integer ID and trim records. The Android host extracts original resources off the UI thread, then initializes a real MenuReduxContext with named catalogs, localized atlas overrides and game-specific Lua callbacks. Native menu rendering uses a 320x480 software framebuffer; the prior title preview is retained only as an error fallback. Initial Play and audio toggle callbacks exist; store transactions, feeding, character/world selection, original persistence, and discontinued social services remain unimplemented. The 2011 UI expects direct menu indexing in some scripts; further Lua compatibility is needed. No device verification yet.

## Pass 4

The early localization format uses a 287-entry DJB2 (seed 5381) hash directory with little-endian u32 hashes and u16 indices. Each language file uses big-endian u16 count and length-prefixed UTF-8 strings. All seven language files decode through EOF. The 3560-byte store BIN uses five scalar fields per item, omitting the later id. The original characters cost 0, 50, 100, 200 and 400 stars; world prices are 0, 200 and 200. These are decoded data, not balancing guesses. Original menu callbacks now expose price, title, description and initial ownership. Purchasing remains disabled until the original currency and persistent save mechanics are implemented. Fractional portrait atlas coordinates are rounded down at both edges by HydraLegacy; original subpixel UVs remain unreconstructed.

## Pass 5

The original Lua uses zero-based item indices and a one-based character argument for loadGame. The original store contains 5 characters, 3 worlds, 4 power-up chains (15 upgrade records) and 5 real-money star packs. Local star purchases debit the decoded price, reject duplicates and enforce prerequisite order by selecting the first unowned node in the chain. The final tier is reported as owned. Extra lives map to 10–15 starting shots, as documented in the original localization. The new portable FLING_PROGRESS 1 save stores ownership, currency, audio preferences and selections; it is not recovered iOS serialization. Real-money billing and discontinued social rewards are unavailable. The gameplay preview uses the chosen character texture and world-specific music, but not the original world geometry. Star/fruit earning and feeding are not yet connected.

## Pass 6

Original feeding menu scripts reference getTotalFruit, getHunger (cap 50), setLastFedChar and loadFeedingGround. The original localization confirms fruit is collected in gameplay, then fed to earn stars. The first implementation connects these callbacks to a portable save and a temporary feeding screen using original portrait and fruit art. Fruit spawning, score and star conversion are provisional rather than recovered constants. Full FeedingContext physics, bubble feeding, original feeding animation and the original save ABI are still incomplete.

## Pass 7: world tables

All three world BINs share four aligned resource strings, a count of eight float pairs, ten count-prefixed pattern arrays of 24-byte records (five float32 values and a u32 flag), and a shared 72-byte trailer (three float pairs and eleven u32 words). World counts are 231, 254, 263 placements. levelData.bin starts with four (1,0) u32 pairs and contains seven patterns using the same body. All files decode through EOF. The first two floats are positions; next two are provisionally interpreted as velocity, fifth as scale, and final word is always zero. Auxiliary pairs and trailer are preserved but semantics are unknown. Original world textures are 1024x1024 PVRTC4 PVRs, decoded through Hydra. Pattern order, fruit placement, sheet tiling and scrolling timing are provisional; original atlas section mapping remains unknown.

The three 1024x1024 PVR backgrounds were visually inspected from their compressed color endpoints. Each contains three consecutive 320x1024 strips (960 used pixels wide, 64 padding). The reconstruction draws each from bottom to top, starting with the first strip, then the second and third. The common stars tile is used above the atlas if a world-specific tile is unavailable. The original seam paths are preserved but no seam textures were found in this IPA. Exact transition timing and original parallax still need verification.

## Pass 8

The original tutorial explicitly states that climbing on floating platforms does not consume shots. The preview now supports downward platform latching and a free release; one platform per pattern is placed using an auxiliary level point as a provisional hypothesis, and is removed after the free release. This is not a recovered Box2D implementation. Gameplay uses hud_top_01, hud_bottom_01, side edges, pause01 and the original numbers_blue/green/orange/pink bitmap glyph metrics. Positions are based on gameplay_frame.xml and hud.xml; exact native transitions, HUD alignment, and animation group selection are still incomplete. Android SoundPool preloads original WAVs and supports overlapping sounds. HydraLegacy includes contributor Clavi E. Gnat's reported x86-matched FormatTime source and historical toolchain target; current ARM64 builds retain modern NDK.

## Pass 9: Android startup stability

Device logs identify SIGABRT in __strchr_chk / propagatemark / luaC_step during luaL_openlibs in OriginalMenu initialization. The pinned Hydra revision patches the weak-table mode string scan in Lua 5.1.4. This is consistent with initial extraction delaying menu initialization on a clean install, rather than failure at an AE loop boundary. Android uses a synchronized versioned extraction marker and prevents interaction until native menu initialization finishes; saved progress is left untouched. CI now tests the fetched Lua runtime on host (100 fresh states) and exercises three original menu initializations with 18 seconds of timeline updates each. The actual Android 16 hardware behavior remains to be verified. No new game features are claimed by this stability pass.

## Pass 10: early menu layout and orientation

The title and BBB splash use an AE child anchored to its parent's bottom-right with a center orientation. The early composition has a 320x480 top-left coordinate space; applying the normal sprite anchors put its origin at (160,240) in the portrait viewport. The opt-in early layout recenters this convention. Of 138 animated-button template instances, 52 omit $text because the texture already carries the label; a registered empty default fixes these without replacing the original assets or overriding explicit labels. Early numeric alignment flags 8/16/32 are interpreted as left/center/right (inferred from the menu layouts). Native menus resize to a logical viewport of at least 320x480, stretch only decorative backgrounds and retain original control proportions. The Android host maps touches to that viewport and handles orientation changes without recreating the activity. Gameplay fills portrait screens and preserves its original portrait physics aspect on landscape with extended background art; it is not a new landscape physics layout. The asset probe scans all 40 menus and checks centered title bounds during portrait/landscape resize and multiple animation loops.

Additional early UI compatibility: Lua now supports setMask for cropped raw sprite sheets, DoFunction("Play") for original sound components, and implicit dt in onTick handlers. The original hunger-meter masks specify pixel rectangles inside a raw texture; these must change both displayed geometry and source coordinates rather than leaving a full-sized sprite with only its visible pixels clipped. The original feeding call increments charselection before loadFeedingGround, so its argument is one-based; getHunger remains zero-based. The original loading portrait path is now supplied. Interpolator component FireInterpolator and additional menu-specific callbacks remain unreconstructed.
