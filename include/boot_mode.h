#pragma once

enum class BootMode { FirstBootSetup, PhotoFrame, Settings };

BootMode selectBootMode(bool hasStoredConfig, bool strapGrounded);
