#ifndef AIJSONDB_BACKEND_INTERFACE_H
#define AIJSONDB_BACKEND_INTERFACE_H
#include <string>
#include <vector>
#include <map>
#include <jsoncons/json.hpp>
#include <jsoncons_ext/jsonschema/jsonschema.hpp>
class IBackend
{
public: std::string last_error_message;
public:	std::string jobject_cache_schema;
public: virtual bool db_exists(const std::string& name) = 0;
public: virtual bool db_remove(const std::string& name) = 0;
public: virtual std::string db_name() = 0;
public: virtual int db_init() = 0;
public: virtual void db_clear_cache()=0;
public: virtual int db_bucket_count(const std::string& bucket) = 0;
public: virtual std::string db_bucket_get(const std::string& bucket, int i,bool& isOK) = 0;
public: virtual  int save_data(const std::map<std::string, std::vector<std::string>>& jobject_cache)=0;
public: static  void set_schema_version(jsoncons::json& schema);
public: virtual jsoncons::json set_schema_elemnt(jsoncons::json& schema, const std::string& bucket);
public: virtual std::vector<std::string> get_buckets_from_schema(jsoncons::json& schema);
public: virtual int schema_bucket_total();
public: static bool validate_object(const std::string& bucket, jsoncons::json& jobj, jsoncons::jsonschema::json_schema<jsoncons::json>& compiled,std::string& last_error_message);
public: virtual jsoncons::json db_dump();
};
#endif