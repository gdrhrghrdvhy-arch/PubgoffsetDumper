package com.example.pubgdumper

object Scanner {
    init { System.loadLibrary("scanner") }

    @JvmStatic external fun nativeScan(pid: Int, libName: String, pattern: String): LongArray
    @JvmStatic external fun nativeGetBase(pid: Int, libName: String): Long
}
