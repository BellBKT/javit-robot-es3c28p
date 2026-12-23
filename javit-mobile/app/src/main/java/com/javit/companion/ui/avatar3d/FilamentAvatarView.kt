package com.javit.companion.ui.avatar3d

import android.annotation.SuppressLint
import android.content.Context
import android.view.Choreographer
import android.view.TextureView
import androidx.compose.runtime.*
import androidx.compose.ui.Modifier
import androidx.compose.ui.viewinterop.AndroidView
import com.google.android.filament.IndirectLight
import com.google.android.filament.LightManager
import com.google.android.filament.Renderer
import com.google.android.filament.View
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
            TextureView(ctx).apply {
                isOpaque = false
                val mv = ModelViewer(this)
                viewerRef.value = mv
                setOnTouchListener { _, event ->
                    mv.onTouchEvent(event)
                    true
                }

                // พื้นหลังโปร่งใส (ให้พื้นหลัง Iron Man / JARVIS HUD ด้านหลังโชว์ทะลุได้)
                val engine = mv.engine
                mv.view.blendMode = View.BlendMode.TRANSLUCENT
                mv.scene.skybox = null
                mv.renderer.clearOptions = Renderer.ClearOptions().apply {
                    clear = true
                    clearColor = floatArrayOf(0f, 0f, 0f, 0f)
                }

                // Ambient IBL + ไฟสตูดิโอ 3 จุด ให้เกราะแดง-ทองของ Iron Man เงางามแบบในหนัง
                val sh = floatArrayOf(
                    0.80f, 0.88f, 0.98f,
                    0.15f, 0.17f, 0.22f,
                    0.10f, 0.12f, 0.15f,
                    0.05f, 0.05f, 0.06f,
                    0.0f,  0.0f,  0.0f,
                    0.0f,  0.0f,  0.0f,
                    0.0f,  0.0f,  0.0f,
                    0.0f,  0.0f,  0.0f,
                    0.0f,  0.0f,  0.0f,
                )
                mv.scene.indirectLight = IndirectLight.Builder()
                    .irradiance(3, sh)
                    .intensity(38_000.0f)
                    .build(engine)

                val keyLight = com.google.android.filament.EntityManager.get().create()
                LightManager.Builder(LightManager.Type.DIRECTIONAL)
                    .color(1.0f, 0.96f, 0.90f)
                    .intensity(125_000.0f)
                    .direction(-0.35f, -0.45f, -0.82f)
                    .castShadows(false)
                    .build(engine, keyLight)
                mv.scene.addEntity(keyLight)

                val rimLight = com.google.android.filament.EntityManager.get().create()
                LightManager.Builder(LightManager.Type.DIRECTIONAL)
                    .color(0.25f, 0.85f, 1.0f)   // แสงฟ้า Cyan สะท้อนขอบเกราะแนว Arc Reactor
                    .intensity(80_000.0f)
                    .direction(0.7f, 0.15f, 0.65f)
                    .castShadows(false)
                    .build(engine, rimLight)
                mv.scene.addEntity(rimLight)

                tag = modelReloadKey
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
        val isCustom = customFile.exists() && customFile.length() > 64
        val bytes = if (isCustom) {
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

        if (isCustom) {
            mv.transformToUnitCube()
        } else {
            // จัดตำแหน่งโมเดล 1.72m ให้ยืนตรงหันหน้าเข้ากล้องเต็มตัวที่จุดหมุน (0, 0, -4)
            // (ไม่ใช้ transformToUnitCube เพราะ skinned Mixamo bbox ก่อนเล่นอนิเมชันทำให้สเกลเพี้ยน)
            val asset = mv.asset
            if (asset != null) {
                val tm = mv.engine.transformManager
                val rootInst = tm.getInstance(asset.root)
                val s = 1.55f
                val m = floatArrayOf(
                    s,    0f,   0f,   0f,
                    0f,   s,    0f,   0f,
                    0f,   0f,   s,    0f,
                    0f,  -1.35f, -4.0f, 1f
                )
                tm.setTransform(rootInst, m)
            }
        }
        mv.animator?.let { AvatarAnimationController(it) }
    } catch (_: Exception) {
        null
    }
}
