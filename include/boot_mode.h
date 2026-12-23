#pragma once

enum class BootMode { PhotoFrame, Settings };

BootMode selectBootMode(bool strapGrounded);
