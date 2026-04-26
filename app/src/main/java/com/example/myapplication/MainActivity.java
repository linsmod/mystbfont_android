package com.example.myapplication;

import androidx.appcompat.app.AppCompatActivity;

import android.content.res.AssetManager;
import android.graphics.Bitmap;
import android.graphics.Color;
import android.os.Bundle;
import android.widget.ImageView;
import android.widget.LinearLayout;
import android.widget.TextView;

import com.example.myapplication.databinding.ActivityMainBinding;

public class MainActivity extends AppCompatActivity implements FontRenderer.OnRendererReadyListener {

    static {
        System.loadLibrary("myapplication");
    }

    private ActivityMainBinding binding;
    private long fontCachePtr = 0;
    private FontGLSurfaceView glSurfaceView;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);

        binding = ActivityMainBinding.inflate(getLayoutInflater());
        setContentView(binding.getRoot());

        TextView tv = binding.sampleText;
        tv.setText(stringFromJNI());

        // Initialize with Latin font (Bitmap rendering)
        fontCachePtr = initFontCache(getAssets(), "fonts/NotoSans-Regular.ttf", 48);

        if (fontCachePtr != 0) {
            // Add CJK font as fallback
            boolean added = addFontFallback(fontCachePtr, getAssets(), "fonts/NotoSansCJKjp-Regular.otf");

            renderMultilingualDemo();
        }

        // Add GLES2 rendering view
        addGLES2View();
    }

    private void renderMultilingualDemo() {
        Bitmap bitmap = Bitmap.createBitmap(1000, 600, Bitmap.Config.ARGB_8888);
        bitmap.eraseColor(Color.WHITE);

        int y = 50;
        int step = 80;

        renderText(fontCachePtr, bitmap, "English: Hello World", 50, y); y += step;
        renderText(fontCachePtr, bitmap, "Chinese: 你好，世界！", 50, y); y += step;
        renderText(fontCachePtr, bitmap, "Japanese: こんにちは世界", 50, y); y += step;
        renderText(fontCachePtr, bitmap, "Mixed: Hello 世界!", 50, y); y += step;
        renderText(fontCachePtr, bitmap, "Numeric: 1234567890", 50, y); y += step;

        ImageView imageView = new ImageView(this);
        imageView.setImageBitmap(bitmap);
        imageView.setScaleType(ImageView.ScaleType.FIT_CENTER);
        imageView.setAdjustViewBounds(true);

        LinearLayout.LayoutParams params = new LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.MATCH_PARENT,
                LinearLayout.LayoutParams.WRAP_CONTENT
        );
        params.bottomMargin = 20;
        imageView.setLayoutParams(params);

        binding.getRoot().addView(imageView);
    }

    private void addGLES2View() {
        LinearLayout.LayoutParams params = new LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.MATCH_PARENT,
                600
        );

        glSurfaceView = new FontGLSurfaceView(this);
        glSurfaceView.setLayoutParams(params);
        binding.getRoot().addView(glSurfaceView);

        // Set callback to initialize font cache when renderer is ready
        FontRenderer renderer = glSurfaceView.getFontRenderer();
        renderer.setOnRendererReadyListener(this);
    }

    @Override
    public void onRendererReady(FontRenderer renderer) {
        // Initialize font cache for GLES2 when renderer is ready
        renderer.initFontCache(getAssets(), "fonts/NotoSans-Regular.ttf", 48);
        renderer.addFontFallback(getAssets(), "fonts/NotoSansCJKjp-Regular.otf");
        renderer.setText("GLES2 Rendering: Hello World! 你好世界！");
        renderer.setTextPosition(50, 100);
    }

    @Override
    protected void onDestroy() {
        super.onDestroy();
        if (fontCachePtr != 0) {
            destroyFontCache(fontCachePtr);
            fontCachePtr = 0;
        }
        if (glSurfaceView != null) {
            FontRenderer renderer = glSurfaceView.getFontRenderer();
            if (renderer != null) {
                renderer.cleanup();
            }
        }
    }

    public native String stringFromJNI();
    public native long initFontCache(AssetManager assetManager, String fontPath, int size);
    public native boolean addFontFallback(long cachePtr, AssetManager assetManager, String fontPath);
    public native void renderText(long cachePtr, Bitmap bitmap, String text, int x, int y);
    public native void destroyFontCache(long cachePtr);

    // GLES2 rendering functions
    public native long createGLES2Renderer();
    public native void destroyGLES2Renderer(long rendererPtr);
    public native long initFontCacheGLES2(long rendererPtr, AssetManager assetManager, String fontPath, int size);
    public native void renderTextGLES2(long cachePtr, String text, int x, int y, int width, int height);
}
