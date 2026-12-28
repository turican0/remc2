#include "DlcPackage.h"

#include <algorithm>
#include <cstring>
#include <filesystem>
#include <fstream>

#include "../engine/lzcompress.h"

namespace fs = std::filesystem;

namespace
{
	constexpr char magic[] = "MC2DATZ1";
	constexpr uint64_t maxTotal = (uint64_t)1 << 30;

	std::string Lower(std::string text)
	{
		for (char& c : text)
			if (c >= 'A' && c <= 'Z')
				c += 'a' - 'A';
		return text;
	}

	bool ReadWhole(const fs::path& path, std::vector<uint8_t>& data)
	{
		std::ifstream file(path, std::ios::binary | std::ios::ate);
		if (!file)
			return false;
		const std::streamoff size = file.tellg();
		if (size < 0 || (uint64_t)size > maxTotal)
			return false;
		data.resize((size_t)size);
		file.seekg(0);
		return size == 0 || (bool)file.read((char*)data.data(), size);
	}

	bool WriteWhole(const fs::path& path, const std::vector<uint8_t>& data)
	{
		std::ofstream file(path, std::ios::binary | std::ios::trunc);
		file.write((const char*)data.data(), data.size());
		file.close();
		return !file.fail();
	}
}

std::string DlcPackage::NameError(const std::string& name)
{
	if (name.empty() || name.size() > 255)
		return "wrong length of a file name";
	for (const char c : name)
		if (c < 32 || c > 126 || strchr("\\:*?\"<>|", c)) // only ASCII, the systems keep the other letters differently
			return "wrong character in the file name " + name;
	for (size_t at = 0; at <= name.size();)
	{
		const size_t end = std::min(name.find('/', at), name.size());
		const std::string part = name.substr(at, end - at);
		if (part.empty() || part.back() == '.' || part.back() == ' ') // also . and ..
			return "wrong file name " + name;
		const std::string base = Lower(part.substr(0, part.find('.')));
		if (base == "con" || base == "prn" || base == "aux" || base == "nul" ||
			(base.size() == 4 && (base.compare(0, 3, "com") == 0 || base.compare(0, 3, "lpt") == 0) && base[3] >= '0' && base[3] <= '9'))
			return "the file name " + name + " is reserved by Windows";
		at = end + 1;
	}
	return "";
}

bool DlcPackage::Add(const std::string& name, const Packed& packed, std::string& error)
{
	error = NameError(name);
	if (!error.empty())
		return false;
	if (!m_lower.emplace(Lower(name), name).second)
	{
		error = "the file " + name + " is there twice";
		return false;
	}
	m_files[name] = packed;
	return true;
}

bool DlcPackage::Open(const std::string& path, std::string& error)
{
	*this = DlcPackage();
	m_path = path;
	std::error_code code;
	const fs::path file = fs::u8path(path);
	m_isFolder = fs::is_directory(file, code);
	if (!m_isFolder && !fs::is_regular_file(file, code))
	{
		error = path + " does not exist";
		return false;
	}
	return m_isFolder ? OpenFolder(error) : OpenFile(error);
}

bool DlcPackage::OpenFolder(std::string& error)
{
	const fs::path root = fs::u8path(m_path);
	std::error_code code;
	fs::recursive_directory_iterator item(root, code);
	for (; !code && item != fs::recursive_directory_iterator(); item.increment(code))
	{
		if (item->path().filename().u8string()[0] == '.') // .git and similar
		{
			item.disable_recursion_pending();
			continue;
		}
		if (item->is_regular_file(code) && !Add(item->path().lexically_relative(root).generic_u8string(), Packed(), error))
			return false;
	}
	if (code)
		error = m_path + " cannot be read";
	return !code;
}

bool DlcPackage::OpenFile(std::string& error)
{
	if (!ReadWhole(fs::u8path(m_path), m_data))
	{
		error = m_path + " cannot be read";
		return false;
	}
	error = m_path + " is not a DLC or it is damaged";
	if (m_data.size() < 12 || memcmp(m_data.data(), magic, 8) != 0)
		return false;
	const auto get32 = [this](size_t at) { return (uint32_t)m_data[at] | (uint32_t)m_data[at + 1] << 8 | (uint32_t)m_data[at + 2] << 16 | (uint32_t)m_data[at + 3] << 24; };
	const uint32_t count = get32(8);
	size_t at = 12;
	uint64_t total = 0;
	for (uint32_t i = 0; i < count; i++)
	{
		if (at >= m_data.size() || m_data.size() - at < (size_t)1 + m_data[at] + 8)
			return false;
		const std::string name((const char*)&m_data[at] + 1, m_data[at]);
		at += 1 + name.size();
		Packed packed;
		packed.size = get32(at);
		packed.packedSize = get32(at + 4);
		packed.at = at += 8;
		total += packed.size;
		if (packed.packedSize > m_data.size() - at || total > maxTotal)
			return false;
		at += packed.packedSize;
		std::string nameError;
		if (!Add(name, packed, nameError))
		{
			error = m_path + ": " + nameError;
			return false;
		}
	}
	if (at != m_data.size())
		return false;
	error.clear();
	return true;
}

bool DlcPackage::Read(const std::string& name, std::vector<uint8_t>& data) const
{
	const auto file = m_files.find(name);
	if (file == m_files.end())
		return false;
	if (m_isFolder)
		return ReadWhole(fs::u8path(m_path) / fs::u8path(name), data);
	const Packed& packed = file->second;
	data = packed.size ? LzDecompress(m_data.data() + packed.at, packed.packedSize, packed.size) : std::vector<uint8_t>();
	return data.size() == packed.size;
}

bool DlcPackage::ReadText(const std::string& name, std::string& text) const
{
	std::vector<uint8_t> data;
	if (!Read(name, data))
		return false;
	text.assign(data.begin(), data.end());
	return true;
}

std::vector<std::string> DlcPackage::Names(const std::string& folder) const
{
	std::vector<std::string> names;
	for (const auto& file : m_files)
		if (file.first.compare(0, folder.size(), folder) == 0)
			names.push_back(file.first);
	return names;
}

std::string DlcPackage::Similar(const std::string& name) const
{
	const auto file = m_lower.find(Lower(name));
	return file == m_lower.end() ? "" : file->second;
}

bool DlcPackage::Pack(const std::string& folder, const std::string& file, std::string& error)
{
	DlcPackage package;
	if (!package.Open(folder, error))
		return false;
	if (!package.m_isFolder)
	{
		error = folder + " is not a folder";
		return false;
	}
	std::vector<uint8_t> out(magic, magic + 8);
	const auto put32 = [&out](uint32_t value) { for (int i = 0; i < 4; i++) out.push_back((uint8_t)(value >> 8 * i)); };
	put32((uint32_t)package.m_files.size());
	for (const std::string& name : package.Names())
	{
		std::vector<uint8_t> data;
		if (!package.Read(name, data))
		{
			error = name + " cannot be read";
			return false;
		}
		const std::vector<uint8_t> packed = LzCompress(data.data(), data.size());
		out.push_back((uint8_t)name.size());
		out.insert(out.end(), name.begin(), name.end());
		put32((uint32_t)data.size());
		put32((uint32_t)packed.size());
		out.insert(out.end(), packed.begin(), packed.end());
	}
	if (!WriteWhole(fs::u8path(file), out))
	{
		error = file + " cannot be written";
		return false;
	}
	return true;
}

bool DlcPackage::Unpack(const std::string& file, const std::string& folder, std::string& error)
{
	DlcPackage package;
	if (!package.Open(file, error))
		return false;
	std::error_code code;
	const fs::path root = fs::u8path(folder);
	if (fs::exists(root, code)) // never over somebody's work
	{
		error = folder + " already exists";
		return false;
	}
	for (const std::string& name : package.Names())
	{
		std::vector<uint8_t> data;
		if (!package.Read(name, data))
		{
			error = name + " is damaged";
			return false;
		}
		const fs::path out = root / fs::u8path(name);
		fs::create_directories(out.parent_path(), code);
		if (!WriteWhole(out, data))
		{
			error = out.u8string() + " cannot be written";
			return false;
		}
	}
	return true;
}
