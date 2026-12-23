package com.javit.companion.ui.avatar3d

import android.annotation.SuppressLint
import android.content.Context
import android.view.Choreographer
import android.view.SurfaceView
import androidx.compose.runtime.*
import androidx.compose.ui.Modifier
import androidx.compose.ui.viewinterop.AndroidView
import com.google.android.filament.LightManager
import com.google.android.filament.Skybox
import com.google.android.filament.utils.ModelViewer
import com.google.android.filament.utils.Utils
import java.io.File
import java.nio.ByteBuffer

/**
 * แสดงผลตัวละคร JAVIT 3D (.glb) ด้วย Google Filament + รองรับหมุนดูด้วยนิ้วและ Cross-Fade 8 Animation
 */
@SuppressLint("ClickableViewAccessibility")
@Composable
fun FilamentAvatarView(
    targetState: AvatarAnimState,
    modelReloadKey: Int,
    modifier: Modifier = Modifier
) {
    val latestState by rememberUpdatedState(targetState)
    val controllerRef = remember { mutableStateOf<AvatarAnimationController?>(null) }
    val viewerRef = remember { mutableStateOf<ModelViewer?>(null) }

    LaunchedEffect(targetState, controllerRef.value) {
        controllerRef.value?.setState(targetState)
    }

    DisposableEffect(Unit) {
        val choreographer = Choreographer.getInstance()
        var lastFrameNs = 0L
        val frameCallback = object : Choreographer.FrameCallback {
            override fun doFrame(frameTimeNanos: Long) {
                choreographer.postFrameCallback(this)
                val mv = viewerRef.value ?: return
                if (lastFrameNs == 0L) lastFrameNs = frameTimeNanos
                val dt = (frameTimeNanos - lastFrameNs) / 1_000_000_000f
                lastFrameNs = frameTimeNanos
                controllerRef.value?.setState(latestState)
                controllerRef.value?.tick(dt)
                mv.render(frameTimeNanos)
            }
        }
        choreographer.postFrameCallback(frameCallback)
        onDispose {
            choreographer.removeFrameCallback(frameCallback)
        }
    }

    AndroidView(
        modifier = modifier,
        factory = { ctx ->
            Utils.init()
            SurfaceView(ctx).apply {
                val mv = ModelViewer(this)
                viewerRef.value = mv
                setOnTouchListener { _, event ->
                    mv.onTouchEvent(event)
                    true
                }

                // พื้นหลังสีเข้มเข้ากับธีมแอป + แสง 3D แบบ Soft Studio
                val engine = mv.engine
                mv.scene.skybox = Skybox.Builder()
                    .color(0.06f, 0.09f, 0.16f, 1.0f)
                    .build(engine)

                val keyLight = com.google.android.filament.EntityManager.get().create()
                LightManager.Builder(LightManager.Type.DIRECTIONAL)
                    .color(1.0f, 0.98f, 0.95f)
                    .intensity(110_000.0f)
                    .direction(-0.35f, -0.5f, -0.8f)
                    .castShadows(false)
                    .build(engine, keyLight)
                mv.scene.addEntity(keyLight)

                val fillLight = com.google.android.filament.EntityManager.get().create()
                LightManager.Builder(LightManager.Type.DIRECTIONAL)
                    .color(0.75f, 0.88f, 1.0f)
                    .intensity(55_000.0f)
                    .direction(0.6f, 0.2f, -0.7f)
                    .castShadows(false)
                    .build(engine, fillLight)
                mv.scene.addEntity(fillLight)

                loadGlbModel(ctx, mv)?.let { controllerRef.value = it }
            }
        },
        update = { view ->
            val tagKey = view.tag as? Int
            if (tagKey != modelReloadKey) {
                view.tag = modelReloadKey
                viewerRef.value?.let { mv ->
                    loadGlbModel(view.context, mv)?.let { controllerRef.value = it }
                }
            }
        }
    )
}

private fun loadGlbModel(context: Context, mv: ModelViewer): AvatarAnimationController? {
    return try {
        val customFile = File(context.filesDir, "custom_avatar.glb")
        val bytes = if (customFile.exists() && customFile.length() > 64) {
            customFile.readBytes()
        } else {
            context.assets.open("models/javit_avatar.glb").use { it.readBytes() }
        }
        val buffer = ByteBuffer.allocateDirect(bytes.size).apply {
            put(bytes)
            rewind()
        }
        mv.destroyModel()
        mv.loadModelGlb(buffer)
        mv.transformToUnitCube()
        mv.animator?.let { AvatarAnimationController(it) }
    } catch (_: Exception) {
        null
    }
}
