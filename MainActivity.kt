package com.example.pubgdumper

import android.os.Bundle
import android.widget.Button
import android.widget.EditText
import android.widget.TextView
import androidx.appcompat.app.AppCompatActivity
import java.util.concurrent.Executors

class MainActivity : AppCompatActivity() {
    private val ex = Executors.newSingleThreadExecutor()

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        setContentView(R.layout.activity_main)

        val log = findViewById<TextView>(R.id.log)
        val key = findViewById<EditText>(R.id.key)

        findViewById<Button>(R.id.btnDump).setOnClickListener {
            ex.execute {
                try {
                    val res = Dumper.dump(this)
                    runOnUiThread {
                        log.append("OK:\n${res.toString(2)}\n")
                    }
                } catch (e: Exception) {
                    runOnUiThread { log.append("ERR: ${e.message}\n") }
                }
            }
        }
    }
}
