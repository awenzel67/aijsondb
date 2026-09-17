#ifndef DOMINODBLIB_BE_H
#define DOMINODBLIB_BE_H
#include "aijsondbimporter.hpp"
#include "aijsondbbackend.hpp"
#include <memory>
namespace DB_BE {
	int aijsondb_load_data(IBackend* backend, const char* filepath_schema);
	int aijsondb_load_data(const char* connectionString, const char* filepath_schema);
	//int aijsondb_save_data(const char* name);
	//int aijsondb_save_data(IBackend* backend );

	int aijsondb_query(const char* query, char* buffer, int nbuffer);
	int aijsondb_query_result_set(const char* query);
	int aijsondb_result_set_next(int index_result_set, int index_next, char* bucket, int nbucket, char* buffer, int nbuffer, int* isArray);
	int aijsondb_result_set_clear(int index_result_set);
	int aijsondb_free_data();
	const std::string aijsondb_last_error();
	bool register_importer(std::unique_ptr<IBulkImporter>& importer);
	void clear_importer(std::unique_ptr<IBulkImporter>& importer);
	IBulkImporter* get_importer(const std::string& ending);

	int aijsondb_load_data_with_cache(
		const char* connection_string,
		const char* json_filename,
		const char* schema
	);

	IBackend* get_backend(const char* connection_string);
	IBackend* get_current_backend();
	/*
	IBackend* get_object_cache();
	*/
	std::string* get_jobject_cache_schema();
	

}
#endif