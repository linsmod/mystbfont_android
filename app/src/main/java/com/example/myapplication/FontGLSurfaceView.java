package com.example.myapplication;

import android.content.Context;
import android.opengl.GLSurfaceView;
import android.util.AttributeSet;

public class FontGLSurfaceView extends GLSurfaceView {

    private FontRenderer renderer;

    public FontGLSurfaceView(Context context) {
        super(context);
        init();
    }

    public FontGLSurfaceView(Context context, AttributeSet attrs) {
        super(context, attrs);
        init();
    }

    private void init() {
        setEGLContextClientVersion(2); // OpenGL ES 2.0
        setPreserveEGLContextOnPause(true);
        renderer = new FontRenderer();
        setRenderer(renderer);
        setRenderMode(GLSurfaceView.RENDERMODE_WHEN_DIRTY);
    }

    public FontRenderer getFontRenderer() {
        return renderer;
    }
}
