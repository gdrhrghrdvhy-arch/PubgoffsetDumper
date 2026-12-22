package com.example.pubgdumper

import android.content.Context
import org.json.JSONObject
import java.io.File
import java.text.SimpleDateFormat
import java.util.Date

object Dumper {
    private val PUBG_PACKAGES = listOf(
        "com.tencent.ig",
        "com.pubg.imobile",
        "com.pubg.krmobile",
        "com.rekoo.pubgm",
        "com.vng.pubgmobile",
        "com.tencent.tmgp.pubgmhd"
    )

    fun findPubgPid(): Pair<String, Int>? {
        for (pkg in PUBG_PACKAGES) {
            val pid = pidOf(pkg)
            if (pid > 0) return pkg to pid
        }
        return null
    }

    private fun pidOf(pkg: String): Int {
        return try {
            val p = ProcessBuilder("su", "-c", "pidof $pkg")
                .redirectErrorStream(true).start()
            val out = p.inputStream.bufferedReader().readText().trim()
            p.waitFor()
            if (out.isEmpty()) 0 else out.split(" ").first().toInt()
        } catch (_: Exception) { 0 }
    }

    fun dump(ctx: Context): JSONObject {
        val found = findPubgPid() ?: error("PUBG не запущен")
        val (pkg, pid) = found

        val patterns = JSONObject(
            ctx.assets.open("patterns.json").bufferedReader().use { it.readText() }
        ).getJSONObject("patterns")

        val base = Scanner.nativeGetBase(pid, "libUE4.so")
        if (base == 0L) error("libUE4.so не найден в памяти")

        val result = JSONObject()
        result.put("package", pkg)
        result.put("pid", pid)
        result.put("base", "0x" + java.lang.Long.toHexString(base))
        result.put("timestamp", SimpleDateFormat("yyyy-MM-dd HH:mm:ss").format(Date()))

        val offsets = JSONObject()
        val keys = patterns.keys()
        while (keys.hasNext()) {
            val name = keys.next()
            val pattern = patterns.getString(name)
            val hits = Scanner.nativeScan(pid, "libUE4.so", pattern)
            if (hits.isNotEmpty()) {
                val off = hits[0] - base
                offsets.put(name, "0x" + java.lang.Long.toHexString(off))
            } else {
                offsets.put(name, null)
            }
        }
        result.put("offsets", offsets)

        val outDir = File("/sdcard/PUBGOffsets")
        outDir.mkdirs()
        val outFile = File(outDir, "offsets.json")
        outFile.writeText(result.toString(2))
        return result
    }
}
