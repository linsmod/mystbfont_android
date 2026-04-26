package com.example.myapplication;

import android.content.res.AssetManager;
import android.opengl.GLSurfaceView;

import javax.microedition.khronos.egl.EGLConfig;
import javax.microedition.khronos.opengles.GL10;

public class FontRenderer implements GLSurfaceView.Renderer {

    public interface OnRendererReadyListener {
        void onRendererReady(FontRenderer renderer);
    }

    private long rendererPtr = 0;
    private long fontCachePtr = 0;
    private String textToRender = "Hello World! 你好世界！";
    private int textX = 50;
    private int textY = 100;
    private int surfaceWidth = 0;
    private int surfaceHeight = 0;
    private OnRendererReadyListener readyListener;

    public void setOnRendererReadyListener(OnRendererReadyListener listener) {
        this.readyListener = listener;
    }

    @Override
    public void onSurfaceCreated(GL10 gl, EGLConfig config) {
        // Create GLES2 renderer
        rendererPtr = createGLES2Renderer();

        // Notify listener that renderer is ready
        if (readyListener != null) {
            readyListener.onRendererReady(this);
        }
    }

    @Override
    public void onSurfaceChanged(GL10 gl, int width, int height) {
        surfaceWidth = width;
        surfaceHeight = height;
    }

    @Override
    public void onDrawFrame(GL10 gl) {
        if (rendererPtr == 0 || fontCachePtr == 0) return;

        renderTextGLES2(fontCachePtr, textToRender, textX, textY, surfaceWidth, surfaceHeight);
    }

    public void initFontCache(AssetManager assetManager, String fontPath, int size) {
        if (rendererPtr == 0) return;

        fontCachePtr = initFontCacheGLES2(rendererPtr, assetManager, fontPath, size);
    }

    public void addFontFallback(AssetManager assetManager, String fontPath) {
        if (fontCachePtr == 0) return;

        addFontFallbackGLES2(fontCachePtr, assetManager, fontPath);
    }

    public void setText(String text) {
        this.textToRender = text;
    }

    public void setTextPosition(int x, int y) {
        this.textX = x;
        this.textY = y;
    }

    public void cleanup() {
        if (fontCachePtr != 0) {
            destroyFontCacheGLES2(fontCachePtr);
            fontCachePtr = 0;
        }
        if (rendererPtr != 0) {
            destroyGLES2Renderer(rendererPtr);
            rendererPtr = 0;
        }
    }

    // Native methods
    private native long createGLES2Renderer();
    private native void destroyGLES2Renderer(long rendererPtr);
    private native long initFontCacheGLES2(long rendererPtr, AssetManager assetManager, String fontPath, int size);
    private native boolean addFontFallbackGLES2(long cachePtr, AssetManager assetManager, String fontPath);
    private native void renderTextGLES2(long cachePtr, String text, int x, int y, int width, int height);
    private native void destroyFontCacheGLES2(long cachePtr);
}
