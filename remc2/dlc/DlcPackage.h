#pragma once
#ifndef DLC_PACKAGE_H
#define DLC_PACKAGE_H

// Files of one DLC: a folder or a .binz file (docs/dlc-format.md, chapter 2 and appendix A). A DLC comes from the
// internet, so nothing in it is trusted.

#include <cstdint>
#include <map>
#include <string>
#include <vector>

class DlcPackage
{
public:
	bool Open(const std::string& path, std::string& error);
	bool Has(const std::string& name) const { return m_files.count(name) != 0; }
	bool Read(const std::string& name, std::vector<uint8_t>& data) const;
	bool ReadText(const std::string& name, std::string& text) const;
	std::vector<std::string> Names(const std::string& folder = "") const; // sorted; "texts/"
	std::string Similar(const std::string& name) const; // the same name with other upper and lower case, or empty

	static bool Pack(const std::string& folder, const std::string& file, std::string& error);
	static bool Unpack(const std::string& file, const std::string& folder, std::string& error);
	static std::string NameError(const std::string& name); // empty: a good name

private:
	struct Packed { size_t at = 0; uint32_t size = 0, packedSize = 0; };
	bool OpenFolder(std::string& error);
	bool OpenFile(std::string& error);
	bool Add(const std::string& name, const Packed& packed, std::string& error);

	std::string m_path;
	bool m_isFolder = false;
	std::vector<uint8_t> m_data; // of the .binz
	std::map<std::string, Packed> m_files;
	std::map<std::string, std::string> m_lower;
};

#endif //DLC_PACKAGE_H
