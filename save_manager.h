#pragma once

#include "playthrough.h"
#include "visualizer.h"

class SaveManager {
public:
	void save(const Playthrough& run, ViewMode view) const;
	Playthrough load(ViewMode& view) const;

private:
	static unsigned checksum(const std::string& data);
};
