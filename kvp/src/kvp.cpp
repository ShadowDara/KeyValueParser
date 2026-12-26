// KeyValue Parser Implementation

#include <kvp/kvp.hpp>

namespace
{
	// Trims spaces, tabs and the '\r' of Windows line endings
	std::string_view trim(std::string_view sv)
	{
		const std::size_t start = sv.find_first_not_of(" \t\r");
		if (start == std::string_view::npos) return {};
		const std::size_t end = sv.find_last_not_of(" \t\r");
		return sv.substr(start, end - start + 1);
	}

	// True if the line is an entry (not a comment) with the given key
	bool has_key(std::string_view line, std::string_view key)
	{
		line = trim(line);
		if (line.empty() || line.front() == '#') return false;
		const std::size_t pos = line.find('=');
		return pos != std::string_view::npos &&
			trim(line.substr(0, pos)) == trim(key);
	}
}

#pragma region Parser Implementation

// Function to parse key-value pairs from a string.
// The input string is expected to have the format:
std::unordered_map<std::string, std::string>
	KeyValueParser::parse_kvp(const std::string& input)
{
	// Will disappear in a Export,
	// but for now it is here to prevent usage of the old function.
	assert(false && "This function is deprecated, use parse_kvp2 !!");

	bool useBuffer1 = true;

	std::string buffer1;
	std::string buffer2;

	std::unordered_map<std::string, std::string> result;

	for (size_t i = 0; i < input.size(); i++)
	{
		if (input[i] == '=')
		{ 
			useBuffer1 = !useBuffer1;
		}
		else if (input[i] == '\n')
		{
			useBuffer1 = !useBuffer1;
			if (buffer1.empty() || buffer2.empty())
			{
				continue;
			}
			result[buffer1] = buffer2;
			buffer1.clear();
			buffer2.clear();

		}
		else if (useBuffer1)
		{
			buffer1 += input[i];
		}
		else
		{
			buffer2 += input[i];
		}
	}

	return result;
}


// Newer KeyValueParser Function
std::unordered_map<std::string, std::string>
	KeyValueParser::parse_kvp2(const std::string& input)
{
	std::stringstream ss(input);
	std::string line;

	std::unordered_map<std::string, std::string> result;

	// Iterate per Line
	while (std::getline(ss, line)) {
		const std::string_view view = trim(line);

		// Empty lines and comments
		if (view.empty() || view.front() == '#') continue;

		const auto pos = view.find('=');
		if (pos == std::string_view::npos) continue;

		const std::string_view key = trim(view.substr(0, pos));
		const std::string_view value = trim(view.substr(pos + 1));
		if (key.empty()) continue;

		// The first value wins, copy only now
		if (!result.emplace(std::string(key), std::string(value)).second) {
			std::cerr << "Duplicate key found: " << key << "\n";
		}
	}

	return result;
}

#pragma endregion

#pragma region Writer Implementation

// Add a new entry to the unordered_map
std::unordered_map<std::string, std::string>
KeyValueParser::append_entry(
	const std::string& entryname,
	const std::string& entryvalue,
	const std::unordered_map<std::string, std::string>& kvp
)
{
	std::unordered_map<std::string, std::string> result = kvp;

	// Check if the Entry already exists, if it does,
	// we will not add it again.
	if (result.find(entryname) != result.end()) {
		std::cerr << "Entry already exists!: " << entryname 
			<< " Value: " << entryvalue << "\n";
		// optionally throw or skip
	}
	else
	{
		result[entryname] = entryvalue;
	}

	return result;
}

// Overwrite a key-value pair in the unordered_map
std::unordered_map<std::string, std::string>
KeyValueParser::overwrite_entry(
	const std::string& entryname,
	const std::string& entryvalue,
	const std::unordered_map<std::string, std::string>& kvp
)
{
	std::unordered_map<std::string, std::string> result = kvp;

	// Check if the entry exists, if it does, we will overwrite it,
	if (result.find(entryname) != result.end()) {
		result[entryname] = entryvalue;
	}
	else
	{
		std::cerr << "Entry does not exist! " << entryname << "\n";
	}

	return result;
}

// Delete a key-value pair from the unordered_map
std::unordered_map<std::string, std::string>
KeyValueParser::delete_entry(const std::string& entryname,
	const std::unordered_map<std::string, std::string>& kvp)
{ 
	std::unordered_map<std::string, std::string> result = kvp;

	// Check if the entry exists, if it does, we will delete it,
	if (result.find(entryname) != result.end()) {
		result.erase(entryname);
	}
	else
	{
		std::cerr << "Entry doesnt exist! : " << entryname << "\n";
	}

	return result;
}

#pragma endregion

#pragma region Source Writer Implementation

// Add a new Line to the Config
std::string KeyValueParser::append_entry(
	const std::string& entryname,
	const std::string& entryvalue,
	const std::string& input
)
{
	std::string output = input;
	if (!output.empty() && output.back() != '\n') output += '\n';
	return output + entryname + "=" + entryvalue + "\n";
}

// Overwrite a key-value pair in the original config string.
// Keeps all comments and empty lines intact.
std::string KeyValueParser::overwrite_entry(
	const std::string& entryname,
	const std::string& entryvalue,
	const std::string& input
)
{
	std::stringstream ss(input);
	std::string line;
	std::string output;
	bool replaced = false;

	while (std::getline(ss, line)) {
		if (has_key(line, entryname)) {
			const bool crlf = line.ends_with('\r');
			line = entryname + "=" + entryvalue + (crlf ? "\r" : "");
			replaced = true;
		}
		output += line + "\n";
	}

	// If the key was not found, append it at the end
	if (!replaced) {
		output += entryname + "=" + entryvalue + "\n";
	}

	return output;
}

// Delete a key-value pair from the original config string.
// Keeps all comments and empty lines intact.
std::string KeyValueParser::delete_entry(
	const std::string& entryname,
	const std::string& input
)
{
	std::stringstream ss(input);
	std::string line;
	std::string output;

	while (std::getline(ss, line)) {
		if (!has_key(line, entryname)) {
			output += line + "\n";
		}
	}

	return output;
}

#pragma endregion

// License: MIT License Shadowdara 2026
// End KVP Parser Implementation

// kvp.cpp
