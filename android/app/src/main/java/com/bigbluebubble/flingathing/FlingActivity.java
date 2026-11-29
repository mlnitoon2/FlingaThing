package com.bigbluebubble.flingathing;
import android.app.Activity;
import android.os.Bundle;
import android.graphics.*;
import android.view.*;
import android.media.MediaPlayer;
import android.media.SoundPool;
import android.media.AudioAttributes;
import java.util.HashMap;
import java.util.HashSet;
import java.util.Map;
import java.util.Set;
import android.content.res.AssetFileDescriptor;
import java.io.*;
import java.nio.charset.StandardCharsets;

public final class FlingActivity extends Activity {
    static {
        System.loadLibrary("flingathing");
    }
    static native void reset(int seed);
    static native void resetWithUpgrades(int seed, int extra);
    static native int[] originalSelection();
    static native boolean fling(float x, float y);
    static native float[] frame(float dt);
    static native int[] cell(String xml, String name);
    static native boolean loadPlayerAnimations(byte[] data);
    static native int[] playerFrame(float seconds, int group);
    static native String[] loadTitle(byte[] data);
    static native float[] titleFrame(float seconds);
    static native boolean openOriginalMenu(String root);
    static native boolean renderOriginalMenu(float dt, int[] pixels, int width, int height);
    static native void originalMenuTouch(int action, float x, float y);
    static native boolean takeOriginalStart();
    static native boolean originalMusicOn();
    static native boolean originalSoundOn();
    static native String takeOriginalMusic();
    static native String takeOriginalSound();
    static native void originalTitle();
    static native String[] loadWorld(byte[] data);
    static native int[] decodePvr(byte[] data);
    static native int takeFeed();
    static native int[] feedingStats();
    static native boolean feedFruit();
    static native void creditFruit();
    private static final Object ASSET_LOCK = new Object();
    private GameView game;
    private boolean menuPreparing = true;
    private SoundPool effects;
    private final Map<String, Integer> sounds = new HashMap<>();
    private final Set<Integer> loadedSounds = new HashSet<>();

    private void initEffects() {
        effects =
            new SoundPool.Builder()
                .setMaxStreams(8)
                .setAudioAttributes(new AudioAttributes.Builder()
                                        .setUsage(AudioAttributes.USAGE_GAME)
                                        .setContentType(AudioAttributes.CONTENT_TYPE_SONIFICATION)
                                        .build())
                .build();
        effects.setOnLoadCompleteListener((pool, id, status) -> {
            if (status == 0)
                loadedSounds.add(id);
        });
        try {
            for (String name : getAssets().list("audio/sfx")) {
                if (!name.endsWith(".wav"))
                    continue;
                try (AssetFileDescriptor fd = getAssets().openFd("audio/sfx/" + name)) {
                    int id = effects.load(fd, 1);
                    if (id != 0)
                        sounds.put("audio/sfx/" + name, id);
                } catch (IOException ignored) {
                }
            }
        } catch (IOException ignored) {
        }
    }

    private void copyAssets(String path, File target) throws IOException {
        String[] children = getAssets().list(path);
        if (children != null && children.length > 0) {
            if (!target.isDirectory() && !target.mkdirs())
                throw new IOException("Cannot create " + target);
            for (String child : children)
                copyAssets(path.isEmpty() ? child : path + "/" + child, new File(target, child));
        } else {
            try (InputStream in = getAssets().open(path);
                 OutputStream out = new FileOutputStream(target)) {
                byte[] buffer = new byte[65536];
                int n;
                while ((n = in.read(buffer)) != -1)
                    out.write(buffer, 0, n);
            }
        }
    }

    private void prepareMenu() {
        final File root = new File(getFilesDir(), "original-assets-v1");
        new Thread(() -> {
            try {
                synchronized (ASSET_LOCK) {
                    File marker = new File(root, ".complete-v2");
                    if (!marker.isFile()
                        || !new File(root, "menus/suckies_title_screen.xml").isFile()
                        || !new File(root, "xml_bin/movingtitle.bin").isFile()
                        || !new File(root, "text/master_text.bin").isFile()) {
                        if (marker.exists() && !marker.delete())
                            throw new IOException("Cannot invalidate asset marker");
                        if (!root.isDirectory() && !root.mkdirs())
                            throw new IOException("Cannot create asset root");
                        for (String dir : new String[] {"gfx", "font", "menus", "menu_templates",
                                 "xml_resources", "xml_bin", "text", "particles", "audio"})
                            copyAssets(dir, new File(root, dir));
                        if (!marker.createNewFile())
                            throw new IOException("Cannot mark assets complete");
                    }
                }
                runOnUiThread(() -> {
                    if (!isFinishing() && !isDestroyed() && game != null) {
                        android.util.Log.i("FlingMenu", "Initializing original menu");
                        game.useOriginal = openOriginalMenu(root.getAbsolutePath());
                        menuPreparing = false;
                        game.last = 0;
                        game.titlePressed = false;
                        android.util.Log.i(
                            "FlingMenu", "Original menu initialized: " + game.useOriginal);
                        game.invalidate();
                    }
                });
            } catch (Exception e) {
                android.util.Log.e("FlingMenu", "Asset extraction failed", e);
                runOnUiThread(() -> {
                    if (!isFinishing() && !isDestroyed() && game != null) {
                        menuPreparing = false;
                        game.invalidate();
                    }
                });
            }
        }, "fling-assets").start();
    }

    private void playEffect(String path) {
        if (path.isEmpty() || effects == null || !originalSoundOn())
            return;
        String name = path.endsWith(".wav") ? path : path + ".wav";
        if (!name.contains("/"))
            name = "audio/sfx/" + name;
        Integer id = sounds.get(name);
        if (id != null && loadedSounds.contains(id))
            effects.play(id, 1f, 1f, 1, 0, 1f);
    }

    private MediaPlayer music;

    @Override
    public void onCreate(Bundle b) {
        super.onCreate(b);
        initEffects();
        game = new GameView();
        setContentView(game);
        game.post(this::immersive);
        prepareMenu();
    }

    private void immersive() {
        if (!isFinishing() && !isDestroyed())
            getWindow().getDecorView().setSystemUiVisibility(5894);
    }

    @Override
    public void onWindowFocusChanged(boolean focus) {
        super.onWindowFocusChanged(focus);
        if (focus)
            immersive();
    }

    @Override
    protected void onPause() {
        super.onPause();
        if (music != null)
            music.pause();
        if (game != null)
            game.active = false;
        if (effects != null)
            effects.autoPause();
    }

    @Override
    protected void onResume() {
        super.onResume();
        if (effects != null)
            effects.autoResume();
        if (game != null) {
            game.active = true;
            game.last = 0;
            game.invalidate();
        }
        if (music != null && (game == null || !game.useOriginal || originalMusicOn()))
            music.start();
    }

    @Override
    protected void onDestroy() {
        if (music != null) {
            music.release();
            music = null;
        }
        if (effects != null) {
            effects.release();
            effects = null;
        }
        super.onDestroy();
    }

    @Override
    public void onBackPressed() {
        if (game != null && game.feeding) {
            game.feeding = false;
            originalTitle();
            game.invalidate();
        } else if (game != null && game.playing) {
            creditFruit();
            game.playing = false;
            if (game.useOriginal)
                originalTitle();
            playMusic("menu_music");
            game.invalidate();
        } else if (game != null && game.useOriginal) {
            originalMenuTouch(4, 0, 0);
            game.invalidate();
        } else
            super.onBackPressed();
    }

    private void playMusic(String name) {
        if (music != null) {
            music.release();
            music = null;
        }
        try (AssetFileDescriptor a = getAssets().openFd("audio/music/" + name + ".mp3")) {
            music = new MediaPlayer();
            music.setDataSource(a.getFileDescriptor(), a.getStartOffset(), a.getLength());
            music.setLooping(true);
            music.prepare();
            music.start();
        } catch (Exception ex) {
            if (music != null)
                music.release();
            music = null;
        }
    }

    private Bitmap pvr(String path) {
        int[] p = decodePvr(bytes(path + ".pvr"));
        if (p == null || p.length < 3 || p[0] * p[1] != p.length - 2)
            return null;
        return Bitmap.createBitmap(p, 2, p[0], p[0], p[1], Bitmap.Config.ARGB_8888);
    }

    private Bitmap bitmap(String path) {
        try (InputStream s = getAssets().open(path)) {
            return BitmapFactory.decodeStream(s);
        } catch (IOException e) {
            return null;
        }
    }

    private byte[] bytes(String path) {
        try (InputStream s = getAssets().open(path);
             ByteArrayOutputStream o = new ByteArrayOutputStream()) {
            byte[] b = new byte[4096];
            int n;
            while ((n = s.read(b)) != -1)
                o.write(b, 0, n);
            return o.toByteArray();
        } catch (IOException e) {
            return new byte[0];
        }
    }

    private String string(String path) {
        try (InputStream s = getAssets().open(path);
             ByteArrayOutputStream o = new ByteArrayOutputStream()) {
            byte[] b = new byte[4096];
            int n;
            while ((n = s.read(b)) != -1)
                o.write(b, 0, n);
            return new String(o.toByteArray(), StandardCharsets.UTF_8);
        } catch (IOException e) {
            return "";
        }
    }

    private final class GameView extends View {
        final Paint p = new Paint(Paint.ANTI_ALIAS_FLAG | Paint.FILTER_BITMAP_FLAG);
        final Bitmap bg = bitmap("gfx/menus/menu_BG00.png"),
                     title = bitmap("gfx/menus/title01.png"),
                     bubble = bitmap("gfx/bubble_particle.png"),
                     atlas = bitmap("gfx/gameSprites1.png");
        Bitmap worldSheet, worldStars;

        void drawWorld(Canvas c, float elevation) {
            if (worldSheet == null)
                return;
            float remaining = 480, height = Math.max(0, elevation);
            while (remaining > 0) {
                int strip = (int) (height / 1024);
                int within = (int) (height % 1024);
                int span = Math.min(1024 - within, (int) Math.ceil(remaining));
                Bitmap sheet = worldSheet;
                int left = Math.min(strip, 2) * 320;
                int sourceBottom = 1024 - within;
                if (strip >= 3 && worldStars != null) {
                    sheet = worldStars;
                    left = 0;
                    sourceBottom = sheet.getHeight() - (int) (height - 3072) % sheet.getHeight();
                    span = Math.min(sourceBottom, (int) Math.ceil(remaining));
                }
                int width = sheet == worldSheet ? 320 : sheet.getWidth();
                c.drawBitmap(sheet, new Rect(left, sourceBottom - span, left + width, sourceBottom),
                    new RectF(0, remaining - span, 320, remaining), p);
                remaining -= span;
                height += span;
            }
        }

        Bitmap player = bitmap("gfx/thing/thing01_sheet.png"), gameBackground = bg;
        final String hudXml = string("xml_resources/gameSprites1.xml");
        final int[] pauseCell = cell(hudXml, "pause01.png"),
                    topCell = cell(hudXml, "hud_top_01.png"),
                    bottomCell = cell(hudXml, "hud_bottom_01.png"),
                    leftCell = cell(hudXml, "suckies_leftedge.png"),
                    rightCell = cell(hudXml, "suckies_rightedge.png"),
                    platformCell = cell(hudXml, "platform01.png");
        final Bitmap xmode = bitmap("gfx/xmodeSprites1.png");
        final int[] starCell = cell(string("xml_resources/xmodeSprites1.xml"), "Star01.png");
        final BitmapNumbers blueNumbers = new BitmapNumbers("numbers_blue"),
                            greenNumbers = new BitmapNumbers("numbers_green"),
                            orangeNumbers = new BitmapNumbers("numbers_orange"),
                            pinkNumbers = new BitmapNumbers("numbers_pink");
        int characterId = 1, lastScore = 0, lastLevel = 1, lastStars = 0;
        boolean wasFlying = false, wasOver = false;

        void atlasCell(Canvas c, Bitmap sheet, int[] r, float x, float y, float w, float h) {
            if (r != null && r.length == 4)
                image(c, sheet, new Rect(r[0], r[1], r[0] + r[2], r[1] + r[3]), x, y, w, h);
        }

        final class BitmapNumbers {
            final Bitmap image;
            final byte[] metrics;
            final String alphabet;

            BitmapNumbers(String name) {
                image = bitmap("gfx/font/" + name + ".png");
                metrics = bytes("font/" + name + ".font");
                alphabet = new String(bytes("font/" + name + ".alphabet"), StandardCharsets.UTF_16);
            }

            void draw(Canvas c, int value, float center, float top, float scale) {
                String text = Integer.toString(value);
                if (image == null || metrics.length < 7 || (metrics[0] & 255) != 11) {
                    GameView.this.text(c, text, center - 10, top + 20, 18);
                    return;
                }
                float width = 0;
                int spacing = metrics[5], height = metrics[2] & 255, rowGap = metrics[6] & 255;
                for (char ch : text.toCharArray()) {
                    int i = alphabet.indexOf(ch), q = 7 + i * 3;
                    if (i >= 0 && q + 2 < metrics.length)
                        width += Math.max(0, (metrics[q] & 255) + spacing) * scale;
                }
                width -= spacing * scale;
                float x = center - width / 2;
                for (char ch : text.toCharArray()) {
                    int i = alphabet.indexOf(ch), q = 7 + i * 3;
                    if (i < 0 || q + 2 >= metrics.length)
                        continue;
                    int w = metrics[q] & 255,
                        offset = (metrics[q + 1] & 255) * 256 + (metrics[q + 2] & 255);
                    int sx = offset % image.getWidth(),
                        sy = offset / image.getWidth() * (height + rowGap);
                    if (w > 0 && sx + w <= image.getWidth() && sy + height <= image.getHeight())
                        c.drawBitmap(image, new Rect(sx, sy, sx + w, sy + height),
                            new RectF(x, top, x + w * scale, top + height * scale), p);
                    x += Math.max(0, w + spacing) * scale;
                }
            }
        }

        final String[] titlePaths = loadTitle(bytes("xml_bin/movingtitle.bin"));
        final Bitmap[] titleLayers = loadTitleLayers();
        final Bitmap buttons = bitmap("gfx/textSpritesTemp_en.png");
        boolean useOriginal = false, feeding = false;
        Bitmap feedPortrait;
        final Bitmap fruitIcon = bitmap("gfx/fruit_particle.png");

        void startFeeding(int index) {
            feeding = true;
            playing = false;
            feedPortrait = bitmap("gfx/portraits/portrait_thing0" + (index + 1) + "_A.png");
            if (originalMusicOn())
                playMusic("Monster_music");
            invalidate();
        }

        int[] originalPixels;
        Bitmap originalBitmap;
        int menuWidth = 320, menuHeight = 480;
        boolean drawingMenu = false;

        void updateMenuViewport() {
            float fit = Math.min(getWidth() / 320f, getHeight() / 480f);
            if (fit <= 0)
                return;
            int w = Math.max(320, Math.min(2048, Math.round(getWidth() / fit)));
            int h = Math.max(480, Math.min(2048, Math.round(getHeight() / fit)));
            if (originalBitmap == null || menuWidth != w || menuHeight != h) {
                menuWidth = w;
                menuHeight = h;
                if (originalBitmap != null)
                    originalBitmap.recycle();
                originalPixels = new int[w * h];
                originalBitmap = Bitmap.createBitmap(w, h, Bitmap.Config.ARGB_8888);
            }
        }

        @Override
        protected void onSizeChanged(int w, int h, int oldw, int oldh) {
            super.onSizeChanged(w, h, oldw, oldh);
            drag = false;
            titlePressed = false;
            last = 0;
            if (useOriginal)
                originalMenuTouch(3, 0, 0);
            invalidate();
        }

        boolean titlePressed = false;
        float titleTime = 0;

        Bitmap[] loadTitleLayers() {
            if (titlePaths == null)
                return new Bitmap[0];
            Bitmap[] result = new Bitmap[titlePaths.length];
            for (int i = 0; i < result.length; i++)
                result[i] = bitmap(titlePaths[i]);
            return result;
        }

        boolean playing = false, drag = false, active = true, paused = false;
        float downX, downY, tx, ty, scale = 1, scaleY = 1, ox, oy;
        long last = 0;
        float animationTime = 0;
        float[] state;
        int best = getPreferences(0).getInt("best", 0);

        GameView() {
            super(FlingActivity.this);
            reset(1);
            loadPlayerAnimations(bytes("xml_bin/player_sprite_anim.bin"));
            state = frame(0);
            playMusic("menu_music");
        }

        void image(Canvas c, Bitmap b, Rect source, float x, float y, float w, float h) {
            if (b != null)
                c.drawBitmap(b, source, new RectF(x, y, x + w, y + h), p);
        }

        void text(Canvas c, String s, float x, float y, float size) {
            p.setColor(Color.WHITE);
            p.setTextSize(size);
            p.setTypeface(Typeface.DEFAULT_BOLD);
            p.setShadowLayer(2, 1, 1, Color.BLACK);
            c.drawText(s, x, y, p);
            p.clearShadowLayer();
        }

        void start() {
            int[] selected = useOriginal ? originalSelection() : new int[] {1, 0, 0};
            characterId = selected[0];
            lastScore = 0;
            lastLevel = 1;
            lastStars = useOriginal ? feedingStats()[1] : 0;
            wasFlying = false;
            wasOver = false;
            String[] world = loadWorld(bytes("xml_bin/level" + selected[1] + ".bin"));
            worldSheet = world == null ? null : pvr(world[1]);
            worldStars = world == null ? null : pvr(world[3]);
            if (worldStars == null)
                worldStars = pvr("gfx/stars_tile00");
            resetWithUpgrades((int) System.nanoTime(), selected[2]);
            Bitmap sprite = bitmap("gfx/thing/thing0" + selected[0] + "_sheet.png");
            if (sprite != null)
                player = sprite;
            gameBackground = bitmap("gfx/menus/menu_BG0" + selected[1] + ".png");
            state = frame(0);
            playing = true;
            paused = false;
            last = 0;
            animationTime = 0;
            if (!useOriginal || originalMusicOn())
                playMusic(
                    world == null ? "music" : world[0].substring(world[0].lastIndexOf('/') + 1));
            else if (music != null)
                music.pause();
            invalidate();
        }

        @Override
        protected void onDraw(Canvas c) {
            c.drawColor(Color.BLACK);
            if (getWidth() <= 0 || getHeight() <= 0)
                return;
            drawingMenu = false;
            if (!playing && useOriginal) {
                long now = System.nanoTime();
                float dt = last == 0 ? 0 : Math.min(.1f, (now - last) / 1e9f);
                last = now;
                updateMenuViewport();
                if (originalBitmap != null
                    && renderOriginalMenu(dt, originalPixels, menuWidth, menuHeight)) {
                    drawingMenu = true;
                    originalBitmap.setPixels(
                        originalPixels, 0, menuWidth, 0, 0, menuWidth, menuHeight);
                    image(c, originalBitmap, null, 0, 0, getWidth(), getHeight());
                    String track = takeOriginalMusic();
                    if (!track.isEmpty() && originalMusicOn())
                        playMusic(track.substring(track.lastIndexOf('/') + 1).replace(".mp3", ""));
                    if (!originalMusicOn() && music != null && music.isPlaying())
                        music.pause();
                    playEffect(takeOriginalSound());
                    int feed = takeFeed();
                    if (feed >= 0)
                        startFeeding(feed);
                    else if (takeOriginalStart())
                        start();
                    if (active)
                        postInvalidateDelayed(33);
                    return;
                }
                useOriginal = false;
                drawingMenu = false;
            }

            // Gameplay coordinates remain the original portrait 320x480 physics field.
            // Fill portrait displays; in landscape preserve proportions and extend the art.
            image(c, playing ? gameBackground : bg, null, 0, 0, getWidth(), getHeight());
            if (getWidth() <= getHeight()) {
                scale = getWidth() / 320f;
                scaleY = getHeight() / 480f;
                ox = oy = 0;
            } else {
                scale = scaleY = Math.min(getWidth() / 320f, getHeight() / 480f);
                ox = (getWidth() - 320 * scale) / 2;
                oy = (getHeight() - 480 * scaleY) / 2;
            }
            c.save();
            c.translate(ox, oy);
            c.scale(scale, scaleY);
            c.clipRect(0, 0, 320, 480);
            image(c, playing ? gameBackground : bg, null, 0, 0, 320, 480);
            if (feeding) {
                int[] stats = feedingStats();
                image(c, feedPortrait, null, 80, 130, 160, 160);
                text(c, "Feeding Ground", 66, 55, 25);
                text(c, "Fruit: " + stats[0], 18, 92, 18);
                text(c, "Stars: " + stats[1], 180, 92, 18);
                text(c, "Hunger: " + stats[2] + "/50", 90, 330, 19);
                text(c, stats[0] > 0 && stats[2] < 50 ? "Tap to feed" : "No more fruit feeding", 56,
                    380, 18);
                text(c, "Back", 18, 455, 21);
                c.restore();
                return;
            }
            if (!playing) {
                long now = System.nanoTime();
                if (last != 0)
                    titleTime += Math.min(.1f, (now - last) / 1e9f);
                last = now;
                float[] layers = titleFrame(titleTime);
                boolean drawn = false;
                if (layers != null)
                    for (int i = 0; i + 11 < layers.length; i += 12) {
                        int index = (int) layers[i];
                        if (index < 0 || index >= titleLayers.length || titleLayers[index] == null)
                            continue;
                        Bitmap b = titleLayers[index];
                        int x = (int) layers[i + 8], y = (int) layers[i + 9],
                            w = (int) layers[i + 10], h = (int) layers[i + 11];
                        if (w <= 0 || h <= 0) {
                            x = y = 0;
                            w = b.getWidth();
                            h = b.getHeight();
                        }
                        if (x < 0 || y < 0 || x + w > b.getWidth() || y + h > b.getHeight())
                            continue;
                        Matrix m = new Matrix();
                        m.setValues(new float[] {layers[i + 1], layers[i + 3], layers[i + 5],
                            layers[i + 2], layers[i + 4], layers[i + 6], 0, 0, 1});
                        c.save();
                        c.concat(m);
                        p.setAlpha(Math.max(0, Math.min(255, Math.round(layers[i + 7] * 2.55f))));
                        c.drawBitmap(b, new Rect(x, y, x + w, y + h), new RectF(0, 0, w, h), p);
                        p.setAlpha(255);
                        c.restore();
                        drawn = true;
                    }
                if (!drawn)
                    image(c, title, null, 0, 15, 320, 300);
                if (buttons != null)
                    image(c, buttons,
                        new Rect(2, titlePressed ? 684 : 592, 166, titlePressed ? 774 : 682), 78,
                        305, 164, 90);
                else
                    text(c, "PLAY", 130, 345, 25);
                text(c, "High score: " + best, 82, 460, 18);
            } else {
                long now = System.nanoTime();
                float dt = last == 0 ? 0 : (now - last) / 1e9f;
                last = now;
                state = frame(paused ? 0 : dt);
                if (!paused)
                    animationTime += Math.min(dt, .1f);
                drawWorld(c, state[7] - 320 * (1 - state[8]));
                if (state[3] > best) {
                    best = (int) state[3];
                    getPreferences(0).edit().putInt("best", best).apply();
                }
                if (state[10] != 0)
                    atlasCell(c, atlas, platformCell, state[11] - 52.5f,
                        state[12] - 13 - 320 * (1 - state[8]), 105, 26);
                for (int i = 13; i + 3 < state.length; i += 4) {
                    float x = state[i], y = state[i + 1] - 320 * (1 - state[8]);
                    p.setColor(0x9989eaff);
                    float r = 16 * state[i + 3];
                    c.drawCircle(x, y, r * .875f, p);
                    image(c, state[i + 2] != 0 ? fruitIcon : bubble, null, x - r, y - r, r * 2,
                        r * 2);
                }
                float x = state[0], y = state[1];
                if (drag) {
                    p.setColor(Color.WHITE);
                    p.setStrokeWidth(2);
                    c.drawLine(x, y, x - (tx - downX), y - (ty - downY), p);
                }
                int group = drag ? 2 : (state[9] != 0 ? 7 : (state[6] != 0 ? 7 : 0));
                int[] r = playerFrame(animationTime, group);
                Rect crop = new Rect(0, 0, 150, 150);
                if (r != null && r.length == 4 && player != null && r[0] >= 0 && r[1] >= 0
                    && r[2] > r[0] && r[3] > r[1] && r[2] <= player.getWidth()
                    && r[3] <= player.getHeight())
                    crop.set(r[0], r[1], r[2], r[3]);
                image(c, player, crop, x - 36, y - 36, 72, 72);
                atlasCell(c, atlas, leftCell, 0, 0, 13, 480);
                atlasCell(c, atlas, rightCell, 306, 0, 14, 480);
                atlasCell(c, atlas, topCell, 0, -65, 320, 150);
                atlasCell(c, atlas, bottomCell, 0, 397, 320, 83);
                atlasCell(c, atlas, pauseCell, 1, 3, 40, 40);
                greenNumbers.draw(c, (int) state[2], 270, 16, 1.0f);
                blueNumbers.draw(c, (int) state[3], 42, 447, .75f);
                atlasCell(c, xmode, starCell, 118, 449, 23, 23);
                orangeNumbers.draw(c, lastStars, 181, 447, .75f);
                pinkNumbers.draw(c, (int) state[4], 276, 447, .75f);
                if (wasFlying && state[6] == 0)
                    playEffect("audio/sfx/land" + characterId);
                if ((int) state[3] > lastScore)
                    playEffect("audio/sfx/get_cherry");
                if ((int) state[4] > lastLevel)
                    playEffect("audio/sfx/win_level");
                if (state[5] != 0 && !wasOver)
                    playEffect("audio/sfx/lose_game");
                wasFlying = state[6] != 0;
                wasOver = state[5] != 0;
                lastScore = (int) state[3];
                lastLevel = (int) state[4];
                if (state[5] != 0)
                    creditFruit();
                if (paused || state[5] != 0) {
                    p.setColor(0xAA000000);
                    c.drawRect(0, 0, 320, 480, p);
                    text(c, paused ? "Paused" : "Game Over", 90, 210, 26);
                    text(c, paused ? "Tap to resume" : "Tap to retry", 95, 255, 19);
                }
            }
            c.restore();
            if (active && (!playing || (!paused && state[5] == 0)))
                postInvalidateOnAnimation();
        }

        @Override
        public boolean onTouchEvent(android.view.MotionEvent e) {
            if (menuPreparing)
                return true;
            float x = (e.getX() - ox) / scale, y = (e.getY() - oy) / scaleY;
            if (feeding) {
                if (e.getActionMasked() == MotionEvent.ACTION_UP) {
                    if (y > 420 && x < 90) {
                        feeding = false;
                        originalTitle();
                        if (originalMusicOn())
                            playMusic("menu_music");
                    } else if (feedFruit())
                        playEffect("audio/sfx/get_star.wav");
                    invalidate();
                }
                return true;
            }
            if (!playing && useOriginal) {
                int action = e.getActionMasked();
                if (action == MotionEvent.ACTION_DOWN || action == MotionEvent.ACTION_UP
                    || action == MotionEvent.ACTION_MOVE || action == MotionEvent.ACTION_CANCEL)
                    originalMenuTouch(action, e.getX() * menuWidth / Math.max(1, getWidth()),
                        e.getY() * menuHeight / Math.max(1, getHeight()));
                invalidate();
                return true;
            }
            switch (e.getActionMasked()) {
                case MotionEvent.ACTION_DOWN:
                    if (!playing) {
                        titlePressed = x >= 78 && x <= 242 && y >= 305 && y <= 395;
                        invalidate();
                        return true;
                    }
                    if (state[5] != 0) {
                        start();
                        return true;
                    }
                    if (paused) {
                        paused = false;
                        last = 0;
                        playEffect("audio/sfx/pause_menu_stop");
                        invalidate();
                        return true;
                    }
                    if (x < 45 && y < 48) {
                        paused = true;
                        drag = false;
                        playEffect("audio/sfx/pause_menu_start");
                        invalidate();
                        return true;
                    }
                    drag = state[6] == 0 && state[8] >= 1
                        && Math.hypot(x - state[0], y - state[1]) < 75;
                    if (drag)
                        playEffect("audio/sfx/strech" + characterId);
                    downX = tx = x;
                    downY = ty = y;
                    return true;
                case MotionEvent.ACTION_MOVE:
                    tx = x;
                    ty = y;
                    invalidate();
                    return true;
                case MotionEvent.ACTION_UP:
                    if (!playing) {
                        boolean go = titlePressed && x >= 78 && x <= 242 && y >= 305 && y <= 395;
                        titlePressed = false;
                        if (go)
                            start();
                        else
                            invalidate();
                        return true;
                    }
                    if (drag && fling(x - downX, y - downY))
                        playEffect("audio/sfx/shoot" + characterId);
                    drag = false;
                    invalidate();
                    return true;
                case MotionEvent.ACTION_CANCEL:
                    titlePressed = false;
                    drag = false;
                    invalidate();
                    return true;
                default:
                    return true;
            }
        }
    }
}
