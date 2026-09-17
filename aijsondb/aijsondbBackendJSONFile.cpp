#include "aijsondbBackendJSONFFile.h"
#include <filesystem>
#include <jsoncons/json.hpp>
#include <fstream>

namespace fs = std::filesystem;
bool BackendJsonFile::db_exists(const std::string& filepath)
{
	return fs::exists(filepath);
}

bool BackendJsonFile::db_remove(const std::string& filepath) {
	if (std::filesystem::exists(filepath))
	{
		return std::filesystem::remove(filepath);
	}
	return true;
}

void BackendJsonFile::db_clear_cache()
{
	jobject_cache.clear();
}

/*
bool BackendJsonFile::db_init() {
	std::ifstream is(filename);
	if (!is) {
		last_error_message = "Error opening data file";
		return -1;
	}
	jobject_cache.clear();
	jsoncons::json_stream_cursor cursor(is);
	int level = 0;
	int level_array = 0;
	std::string current_key;
	jsoncons::json_decoder<jsoncons::json> decoder;
}
*/

int BackendJsonFile::db_init()
{
	std::ifstream is(filename);
	if (!is) {
		last_error_message = "Error opening data file";
		return -1;
	}
	jobject_cache.clear();
	jsoncons::json_stream_cursor cursor(is);
	int level = 0;
	int level_array = 0;
	std::string current_key;
	jsoncons::json_decoder<jsoncons::json> decoder;

	if (jobject_cache_schema.size() == 0)
	{
		last_error_message = "Schema empty";
		return -1;
	}

	jsoncons::json schema = jsoncons::json::parse(jobject_cache_schema);
	set_schema_version(schema);


	jsoncons::jsonschema::json_schema<jsoncons::json> compiled = jsoncons::jsonschema::make_json_schema(std::move(schema));

	for (; !cursor.done(); cursor.next())
	{
		const auto& event = cursor.current();
		switch (event.event_type())
		{
		case jsoncons::staj_event_type::begin_object:
		{

			if (level == 1 && level_array == 1)
			{
				cursor.read_to(decoder);
				jsoncons::json j = decoder.get_result();
				if (!validate_object(current_key, j, compiled, last_error_message))
				{
					//last_error_message = "Object does not conform to schema";
					return -1;
				}
				std::string sdata;
				j.dump(sdata);
				jobject_cache[current_key].push_back(sdata);
				//std::cout << "Object: " << sdata << std::endl;
			}
			else
			{
				level++;
			}
			break;
		}
		case jsoncons::staj_event_type::end_object:
		{
			level--;
			break;
		}
		case jsoncons::staj_event_type::begin_array:
		{

			level_array++;
			break;
		}
		case jsoncons::staj_event_type::end_array:
		{

			level_array--;
			break;
		}
		case jsoncons::staj_event_type::key:
		{
			if (level == 1)
			{
				current_key = std::string(event.get<jsoncons::string_view>());
				jobject_cache[current_key] = {};
				//std::cout << level << std::endl;
				//std::cout << "Key: " << current_key << std::endl;
			}
			break;
		}
		}
	}
	return 0;
}

int BackendJsonFile::db_bucket_count(const std::string& bucket)
{
	auto it = jobject_cache.find(bucket);

	if (it == jobject_cache.end())
	{
		return -1;
	}

	int ilen = (*it).second.size();
	return ilen;
}

std::string BackendJsonFile::db_bucket_get(const std::string& bucket, int index,bool& isOK)
{
	isOK = false;
	const std::string empty;
	auto it = jobject_cache.find(bucket);
	if (it == jobject_cache.end())
	{
		return empty;
	}
	

	if (index < 0 || index >= jobject_cache[bucket].size())
	{
		return empty;
	}

	std::string val = jobject_cache[bucket][index];
	isOK = true;
	return val;
}


int BackendJsonFile::save_data(const std::map<std::string, std::vector<std::string>>& jobject_cache)
{
	if (filename.empty())
	{
		last_error_message = "Filename empty";
		//last_error_message.append(filename);
		return -1;
	}

	std::string filepath_data = filename;

	if (std::filesystem::exists(filepath_data)) {
		last_error_message = "File already exists: ";
		last_error_message.append(filepath_data);
		return -1;
	}


	std::ofstream file(filepath_data, std::ios::out | std::ios::binary);
	if (!file) {
		last_error_message = "Error opening schema file";
		return -1;
	}
	size_t ibucket = 0;
	size_t nbucket = jobject_cache.size();
	file << "{";
	for (auto kv : jobject_cache) {
		file << "\"" << kv.first << "\" : [" << "\n";
		size_t i = 0;
		for (auto entity : kv.second)
		{
			file << entity;
			if (i + 1 < kv.second.size())
			{
				file << ",";
			}
			file << "\n";
			i++;
		}
		if (ibucket + 1 < nbucket)
		{
			file << "]," << "\n";
		}
		else
		{
			file << "]" << "\n";
		}
		ibucket++;
	}
	file << "}";
	file.close();
	return 0;
}