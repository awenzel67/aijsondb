#include "aijsondbBackend.hpp"
#include <iostream>

bool IBackend::validate_object(const std::string& bucket, jsoncons::json& jobj, jsoncons::jsonschema::json_schema<jsoncons::json>& compiled, std::string& last_error_message)
{
	jsoncons::json jo(jobj);

	jsoncons::json_array<jsoncons::json> jarr;
	jarr.push_back(jo);
	jsoncons::json ja;
	ja[bucket.c_str()] = jarr;
	
	/*
	std::string sh;
	ja.dump(sh);
	std::cout << "Validating object: " << sh << std::endl;
	*/

	bool valid = true;
	try
	{
	   valid=compiled.is_valid(ja);
	}
	catch (const std::exception& e)
	{
		//std::cout << e.what() << "\n";
		last_error_message = e.what();
		valid = false;
	}
	return valid;
}

jsoncons::json IBackend::set_schema_elemnt(jsoncons::json& schema,const std::string& bucket)
{
  jsoncons::json element=schema["properties"][bucket]["items"];
  element.insert_or_assign("$schema", schema["$schema"]);
  return element;
}

std::vector<std::string> IBackend::get_buckets_from_schema(jsoncons::json& schema)
{
	std::vector<std::string> buckets;
	jsoncons::json obj = schema["properties"];
	// Option 1: Using members()

	for (const auto& member : obj.object_range()) {
		buckets.push_back(member.key());
	}
	return buckets;
}


void IBackend::set_schema_version(jsoncons::json& schema)
{
	if (!schema.contains("$schema"))
	{
		schema["$schema"] = jsoncons::jsonschema::schema_version::draft202012();
	}
	else
	{
		std::string schema_version = schema["$schema"].as_string();
		if (schema_version != jsoncons::jsonschema::schema_version::draft4() &&
			schema_version != jsoncons::jsonschema::schema_version::draft6() &&
			schema_version != jsoncons::jsonschema::schema_version::draft7() &&
			schema_version != jsoncons::jsonschema::schema_version::draft201909() &&
			schema_version != jsoncons::jsonschema::schema_version::draft202012())
		{
			if (schema_version.find_first_of("http") == 0)
			{
				schema["$schema"] = jsoncons::jsonschema::schema_version::draft7();
			}
			else
			{
				schema["$schema"] = jsoncons::jsonschema::schema_version::draft202012();
			}
		}
	}
}
int IBackend::schema_bucket_total()
{
	if (jobject_cache_schema.empty())
		return -1;
	jsoncons::json schema = jsoncons::json::parse(jobject_cache_schema);
	if (!schema.contains("properties"))
		return -1;
	jsoncons::json obj = schema["properties"];
	// Option 1: Using members()
	return obj.size();
}
jsoncons::json IBackend::db_dump()
{
	jsoncons::json dump;
	jsoncons::json schema = jsoncons::json::parse(jobject_cache_schema);
	std::vector<std::string> buckets =get_buckets_from_schema(schema);
	bool singleBucket = buckets.size() == 1;
	for (auto it = buckets.begin(); it != buckets.end(); it++)
	{
		std::string bucket = *it;
		jsoncons::json jarray= jsoncons::json::parse("[]");
		int nc = db_bucket_count(bucket);
		for (int i = 0; i < nc; i++)
		{
			bool isOK = false;
			std::string buval=db_bucket_get(bucket, i, isOK);
			if (isOK && !buval.empty())
			{
				jsoncons::json jo = jsoncons::json::parse(buval);
				jarray.push_back(jo);
			}
			else
			{
				jsoncons::json jo = jsoncons::json::parse("{\"error\":true}");
				jarray.push_back(jo);
			}
		}
		dump.insert_or_assign(bucket, jarray);
	}
	return dump;
}