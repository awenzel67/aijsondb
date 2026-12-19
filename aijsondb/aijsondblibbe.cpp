#include "aijsondblibbe.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <mutex>
#include <string>
#include <map>
#include <vector>
#include <jsoncons/json.hpp>
#include <jsoncons_ext/jsonschema/jsonschema.hpp>
#include <fstream>
#include "aijsondbimporter.hpp"
#include "quickjs.h"
#include "quickjs-libc.h"
#include "aijsondbindex.h"
#include "aijsondbresolver.h"
#include "aijsondbloadwithimporter.h"
#include <filesystem>
#include "aijsondbBackendJSONFFile.h"
#include "aijsondbBackendCouchDB.h"

namespace DB_BE {
	std::mutex mtx;
	//static IBackend* _backend=nullptr;cd 
	std::unique_ptr<IBackend> _backend;
	static std::string last_error_message;
	static std::map<size_t, jsoncons::json> result_set_map;
	//void toJsonWithVirtual(JSContext* ctx, const JSValue& jsv, jsoncons::json& j);
	static JSContext* JS_NewCustomContext(JSRuntime* rt)
	{
		JSContext* ctx = JS_NewContext(rt);
		if (!ctx)
			return NULL;
		return ctx;
	}

	void set_backend(IBackend* backend)
	{
		_backend.reset(backend);
	}
	
	int load_cache_and_validate(IBackend* backend);

	
	bool has_suffix(const std::string& str, const std::string& suffix)
	{
		return str.size() >= suffix.size() &&
			str.compare(str.size() - suffix.size(), suffix.size(), suffix) == 0;
	}
	bool has_prefix(const std::string& str, const std::string& suffix)
	{
		return str.size() >= suffix.size() &&
			str.compare(0, suffix.size(), suffix) == 0;
	}

	IBackend* get_backend(const char* connection_string)
	{
		if (connection_string == nullptr)
		{
			return nullptr;
		}
		std::string conn_string(connection_string);
		if (conn_string.empty())
			return nullptr;
		const std::string couch_db = "CouchDB";
		if (has_suffix(conn_string, ".json"))
		{
			return new BackendJsonFile(conn_string);
		}
		else if (has_prefix(conn_string, couch_db))
		{
		   size_t start = couch_db.size() + 1;
		   if (start < conn_string.size())
		   {
			   std::string url(conn_string.begin() + start, conn_string.end());
			   auto database_begin=url.find_last_of('/');
			   if (database_begin + 1 < url.size())
			   {
				   std::string server(url.begin(), url.begin() + database_begin);
				   std::string database(url.begin() + database_begin + 1, url.end());
				   return new BackendCouch(server,database);
			   }
			   else
			   {
				   return nullptr;
			   }
		   }
		   else
		   {
			   return nullptr;
		   }
		}
		else
		{
			return nullptr;
		}
	}


	IBackend* get_current_backend() {
		return _backend.get();
	}

	int aijsondb_load_data(const char* connection_string, const char* filepath_schema) {
		IBackend* back = get_backend(connection_string);
		if (back == nullptr)
			return -1;
		return aijsondb_load_data(back, filepath_schema);
	}

	int aijsondb_load_data(IBackend* backend, const char* filepath_schema) {
		{
			std::lock_guard<std::mutex> lock(mtx);
			last_error_message.clear();
			std::ifstream file(filepath_schema, std::ios::in | std::ios::binary);
			if (!file) {
				last_error_message = "Error opening schema file";
				return -1;
			}
			std::ostringstream ss;
			ss << file.rdbuf(); // Efficiently copies the entire buffer
			backend->jobject_cache_schema = ss.str();
		}
		return load_cache_and_validate(backend);
	}

	int load_cache_and_validate(IBackend* backend)
	{
		std::lock_guard<std::mutex> lock(mtx);
		last_error_message.clear();
		set_backend(backend);
		if (_backend->db_init() != 0)
		{
			last_error_message = _backend->last_error_message;
			return -1;
		}

		return 0;
	}


	static JSValue js_get_schema(JSContext* ctx, JSValueConst this_val, int argc, JSValueConst* argv) {
		std::string val = _backend->jobject_cache_schema;
		JSValue jres = JS_ParseJSON(ctx, val.c_str(), val.size(), "<bucket_object>");
		if (JS_IsException(jres)) {
			char buffer[1024];
			js_error_message(ctx, jres, buffer, 1024);
			printf("Error parsing JSON for bucket_object: %s\n", buffer);
		}
		return jres;
	}

	static JSValue js_get_bucket_object(JSContext* ctx, JSValueConst this_val, int argc, JSValueConst* argv) {
		if (argc < 2)
			return JS_UNDEFINED;

		const char* bucket = JS_ToCString(ctx, argv[0]);
		if (!bucket) {
			return JS_EXCEPTION;
		}

		int index = 0;
		int res = JS_ToInt32(ctx, &index, argv[1]);
		if (res < 0 || index<0)
		{
			JS_FreeCString(ctx, bucket);
			return JS_EXCEPTION;
		}

		bool isOK = false;
		std::string val = _backend->db_bucket_get(bucket, index, isOK);

		

		if (!isOK || val.empty())
		{
			JS_FreeCString(ctx, bucket);
			return JS_UNDEFINED;
		}

		
		JSValue jres = JS_ParseJSON(ctx, val.c_str(), val.size(), "<bucket_object>");
		if (JS_IsException(jres)) {
			char buffer[1024];
			js_error_message(ctx, jres, buffer, 1024);
			printf("Error parsing JSON for bucket_object: %s\n", buffer);
		}
		return jres;
	}

	static JSValue js_get_buckets(JSContext* ctx, JSValueConst this_val, int argc, JSValueConst* argv) {

		JSValue arr = JS_NewArray(ctx);
		size_t i = 0;
		std::string jsschema = _backend->jobject_cache_schema;
		jsoncons::json schema = jsoncons::json::parse(jsschema);
	    _backend->set_schema_version(schema);
		auto buckest=_backend->get_buckets_from_schema(schema);
		for (const auto& pair : buckest) {
			JS_SetPropertyUint32(ctx, arr, i, JS_NewString(ctx, pair.c_str()));
			i++;
		}
		return arr;
	}

	static JSValue js_get_bucket_length(JSContext* ctx, JSValueConst this_val, int argc, JSValueConst* argv) {
		if (argc < 1)
			return JS_UNDEFINED;

		const char* bucket = JS_ToCString(ctx, argv[0]);
		if (!bucket) {
			return JS_EXCEPTION;
		}
		int it = _backend->db_bucket_count(bucket);

		if (it<0)
		{
			JS_FreeCString(ctx, bucket);
			return JS_UNDEFINED;
		}

		int32_t ilen = it;
		JSValue len = JS_NewInt32(ctx, ilen);
		return len;
	}


	int init_functions(JSContext* ctx)
	{
		JSValue global_obj = JS_GetGlobalObject(ctx);

		JSValue get_bucket_object = JS_NewCFunction(ctx, js_get_bucket_object, "aijsondb_bucket_object", 2);
		JS_SetPropertyStr(ctx, global_obj, "aijsondb_bucket_object", get_bucket_object);

		JSValue get_buckets = JS_NewCFunction(ctx, js_get_buckets, "aijsondb_buckets", 0);
		JS_SetPropertyStr(ctx, global_obj, "aijsondb_buckets", get_buckets);

		JSValue get_len_bucket = JS_NewCFunction(ctx, js_get_bucket_length, "aijsondb_bucket_length", 1);
		JS_SetPropertyStr(ctx, global_obj, "aijsondb_bucket_length", get_len_bucket);

		JSValue get_schema = JS_NewCFunction(ctx, js_get_schema, "aijsondb_schema", 0);
		JS_SetPropertyStr(ctx, global_obj, "aijsondb_schema", get_schema);

		JS_FreeValue(ctx, global_obj);
		return 0;
	}

	int aijsondb_query(const char* query, char* buffer, int nbuffer)
	{
		std::lock_guard<std::mutex> lock(mtx);
		JSRuntime* rt;
		JSContext* ctx;
		rt = JS_NewRuntime();
		ctx = JS_NewCustomContext(rt);
		int ifu = init_functions(ctx);
		if (ifu != 0) return -1;

		int init = aijsondb_index(ctx);
		if (init != 0) return -1;

		int ret = 0;
		{
			std::string query_str(query);
			JSValue jsv = JS_Eval(ctx, query_str.c_str(), query_str.size(), "<query>", JS_EVAL_TYPE_GLOBAL);
			//int32_t int_result;
			//JS_ToInt32(ctx, &int_result, jsv);
			//printf("ih==%d\n", int_result);
			if (JS_IsException(jsv)) {
				js_error_message(ctx, jsv, buffer, nbuffer);
				printf("%s\n", buffer);
				JS_FreeValue(ctx, jsv);
				JS_FreeContext(ctx);
				JS_FreeRuntime(rt);
				return -1;
			}
			else {
				JS_FreeValue(ctx, jsv);
			}
		}

		{
			const char* eres = "result";
			JSValue jsv = JS_Eval(ctx, eres, strlen(eres), "<result>", JS_EVAL_TYPE_GLOBAL);
			if (JS_IsException(jsv)) {
				js_error_message(ctx, jsv, buffer, nbuffer);
				JS_FreeValue(ctx, jsv);
				JS_FreeContext(ctx);
				JS_FreeRuntime(rt);
				return -1;
			}
			else {
				//	ResultRows rows;
				//	jsoncons::json j;
				//	walk_objects_and_resolve(ctx,jsv,nullptr,rows,j);
				jsoncons::json j;
				toJsonWithVirtual(ctx, jsv, j);
				if (!j.is_null())
				{
					std::stringstream sst;
					sst << j;
					std::string res = sst.str();
					//std::cout << "Serialized JSON: " << sst.str() << std::endl;
					JS_FreeValue(ctx, jsv);
					buffer[0] = '\0';
					if (res.size() < nbuffer - 1) {
						strcpy(buffer, res.c_str());
					}
					else
					{
						ret = -1;
						const char* error_message = "Buffer too small for result";
						if (strlen(error_message) < nbuffer - 1) {
							strcpy(buffer, error_message);
						}
						//printf("Buffer too small for result\n");
					}
				}
				else
				{
					ret = -1;
					const char* error_message = "result is undefined";
					if (strlen(error_message) < nbuffer - 1) {
						strcpy(buffer, error_message);
					}
				}
				//JS_FreeCString(ctx, gh);
			}
		}
		//printf("Hello vor Ende\n");
		JS_FreeContext(ctx);
		JS_FreeRuntime(rt);
		return ret;
	}
	
	bool isInteger(double value) {
		// Use an epsilon tolerance to handle floating-point rounding errors
		constexpr double epsilon = std::numeric_limits<double>::epsilon();
		return std::fabs(value - std::round(value)) < epsilon;
	}

	
	int aijsondb_free_data()
	{
		std::lock_guard<std::mutex> lock(mtx);
		_backend.reset();
		last_error_message.clear();
		result_set_map.clear();
		return 0;
	}


	const std::string aijsondb_last_error()
	{
		std::lock_guard<std::mutex> lock(mtx);
		return last_error_message;
	}


	std::mutex mtx_importer;
	static std::map<std::string, std::unique_ptr<IBulkImporter>> importers;

	bool register_importer(std::unique_ptr<IBulkImporter>& importer) {

		std::lock_guard<std::mutex> lock(mtx_importer);

		if (importer == nullptr)
			return false;

		std::string ending = importer->ending();
		if (ending.size() == 0)
			return false;
		importers[ending] = std::move(importer);
		return true;
	}

	IBulkImporter* get_importer(const std::string& ending)
	{
		std::lock_guard<std::mutex> lock(mtx_importer);
		if (ending.size() == 0)
			return nullptr;

		auto ef = importers.find(ending);
		if (ef == importers.end())
			return nullptr;
		IBulkImporter* hl = ef->second.get();
		return hl;
	}

	void clear_importer(std::unique_ptr<IBulkImporter>& importer) {

		std::lock_guard<std::mutex> lock(mtx_importer);
		importers.clear();
	}

	int aijsondb_load_data_with_cache (
		const char* filename,
		const char* connection_string,
		const char* schema
	) {

		IBackend* back = get_backend(connection_string);
		if (back == nullptr)
			return -1;

		if (back->db_exists(back->db_name())) {
			return aijsondb_load_data(back, schema);
		}

		if (!std::filesystem::exists(filename)) {
			last_error_message = "File does not exists: ";
			last_error_message.append(filename);
			return -1;
		}

		if (back->db_exists(back->db_name())) {
			last_error_message = "database alread exists: ";
			last_error_message.append(back->db_name());
			return -1;
		}

		if (std::filesystem::exists(schema)) {
			last_error_message = "JSON schema file alread exists: ";
			last_error_message.append(schema);
			return -1;
		}

		std::filesystem::path fpx(filename);
		std::string ext = fpx.extension().string();
		IBulkImporter* importer = get_importer(ext);
		if (importer == nullptr)
		{
			last_error_message = "No importer for: ";
			last_error_message.append(filename);
			return -1;
		}



		std::string error;
		static std::map<std::string, std::vector<std::string>> jobject_cache;
		std::string jobject_cache_schema;
		if (!importer->import(filename, jobject_cache,  jobject_cache_schema, error))
		{
			last_error_message = error;
			return -1;
		}

		if (back->save_data(jobject_cache) != 0)
			return -1;


		std::ofstream file(schema, std::ios::out | std::ios::binary);
		if (!file) {
			last_error_message = "Error opening schema file";
			return -1;
		}

		file << jobject_cache_schema;

		file.close();
		
		_backend.reset(back);
		_backend->jobject_cache_schema = jobject_cache_schema;
		return _backend->db_init();
		return 0;
	}

	std::string* get_jobject_cache_schema() {
		return &(_backend->jobject_cache_schema);
	}


	int aijsondb_query_result_set(const char* query) {

		std::lock_guard<std::mutex> lock(mtx);
		JSRuntime* rt;
		JSContext* ctx;
		rt = JS_NewRuntime();
		ctx = JS_NewCustomContext(rt);
		int ifu = init_functions(ctx);
		if (ifu != 0) return -1;

		int init = aijsondb_index(ctx);
		if (init != 0)
			return -1;

		int nbuffer = 1014;
		char buffer[1024];
		int ret = 0;
		{
			std::string query_str(query);
			JSValue jsv = JS_Eval(ctx, query_str.c_str(), query_str.size(), "<query>", JS_EVAL_TYPE_GLOBAL);
			//int32_t int_result;
			//JS_ToInt32(ctx, &int_result, jsv);
			//printf("ih==%d\n", int_result);
			if (JS_IsException(jsv)) {
				js_error_message(ctx, jsv, buffer, nbuffer);
				last_error_message = buffer;
				printf("%s\n", buffer);
				JS_FreeValue(ctx, jsv);
				JS_FreeContext(ctx);
				JS_FreeRuntime(rt);
				return -1;
			}
			else {
				JS_FreeValue(ctx, jsv);
			}
		}

		{
			const char* eres = "result";
			JSValue jsv = JS_Eval(ctx, eres, strlen(eres), "<result>", JS_EVAL_TYPE_GLOBAL);
			if (JS_IsException(jsv)) {
				js_error_message(ctx, jsv, buffer, nbuffer);
				last_error_message = buffer;
				JS_FreeValue(ctx, jsv);
				JS_FreeContext(ctx);
				JS_FreeRuntime(rt);
				return -1;
			}
			else {
				//	ResultRows rows;
				//	jsoncons::json j;
				//	walk_objects_and_resolve(ctx,jsv,nullptr,rows,j);
				jsoncons::json j;
				toJsonWithVirtual(ctx, jsv, j);
				if (!j.is_null())
				{
					JS_FreeValue(ctx, jsv);
                    if (j.is_array() && j.empty())
					{
						ret = -2;
					}
					else if (j.is_object() && j.empty())
					{
						ret = -3;
					}
					else
					{
						ret = save_result(result_set_map, j);
					}
				}
				else
				{
					ret = -1;
					const char* error_message = "result is undefined";
					if (strlen(error_message) < nbuffer - 1) {
						strcpy(buffer, error_message);
						last_error_message = buffer;
					}
				}
				//JS_FreeCString(ctx, gh);
			}
		}
		//printf("Hello vor Ende\n");
		JS_FreeContext(ctx);
		JS_FreeRuntime(rt);
		return ret;
	}

	int aijsondb_result_set_next(int index_result_set, int index_next, char* bucket, int nbucket, char* buffer, int nbuffer, int* isArray)
	{
		std::lock_guard<std::mutex> lock(mtx);
		if (nbucket <= 0)
			return -1;
		if (nbuffer <= 0)
			return -1;

		*bucket = '\0';
		*buffer = '\0';
		*isArray = 0;


		std::string sbucket;
		bool is_array = false;
		jsoncons::json fragment;
		bool res = get_result(result_set_map, index_result_set, index_next, sbucket, fragment, is_array);
		if (!res)
			return -1;
		if (sbucket.size() > 0)
		{
			if (sbucket.size() < nbucket)
			{
				strcpy(bucket, sbucket.c_str());
			}
			else
			{
				return -1;
			}
		}
		if (is_array)
		{
			*isArray = 1;
		}

		std::stringstream sst;
		sst << fragment;
		std::string sfragment = sst.str();

		if (sfragment.size() > 0)
		{
			if (sfragment.size() < nbuffer)
			{
				strcpy(buffer, sfragment.c_str());
			}
			else
			{
				return -1;
			}
		}

		return 0;
	}

	int aijsondb_result_set_clear(int index_result_set)
	{
		std::lock_guard<std::mutex> lock(mtx);

		if (index_result_set<0)
		{
			return 0;
		}

		auto df = result_set_map.find(index_result_set);
		if (df != result_set_map.end())
		{
			auto err = result_set_map.erase(index_result_set);
			if (err)
			{
				return 0;
			}
		}
		return -1;
	}
}