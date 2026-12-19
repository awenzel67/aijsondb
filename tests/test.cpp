#include <catch2/catch_test_macros.hpp>
#include <fstream>
//#include "../aijsondb/aijsondblib.h"
#include <jsoncons/json.hpp>
#include <jsoncons_ext/jsonschema/jsonschema.hpp>
#include "quickjs.h"
#include "../aijsondb/aijsondbresolver.h"
#include "../aijsondb/aijsondblibbe.h"
#include "../aijsondb/aijsondbBackendJSONFFile.h"
#include "../aijsondb/aijsondbBackendCouchDB.h"
#include <sstream>
#include <filesystem>
#include <memory>

using namespace DB_BE;
enum E_BACKEND {
	E_JSON_FILE=0,
	E_COUCHDB=1
};

E_BACKEND TEST_BACKEND = E_BACKEND::E_JSON_FILE;


const char* test_data_dir()
{
	return TEST_DATA_DIR;
}

std::string set_test_conn_string_no()
{
	if (TEST_BACKEND == E_BACKEND::E_JSON_FILE) {
		std::string path_data = test_data_dir();
		path_data += "500 KB_V3XX.json";
		return path_data;
	}
	else if (TEST_BACKEND == E_BACKEND::E_COUCHDB)
		return "CouchDB http://admin:Tika.Es65@localhost:5984/companyXX";
	return "";
}

std::string set_test_conn_string()
{
	if (TEST_BACKEND == E_BACKEND::E_JSON_FILE)
	{
		std::string path_data = test_data_dir();
		path_data += "500 KB_V3.json";
		return path_data;
	}
	else if (TEST_BACKEND == E_BACKEND::E_COUCHDB)
		return "CouchDB http://admin:Tika.Es65@localhost:5984/company";
	return "";
}

TEST_CASE("Test Domino Load", "[domino]") {
	auto path_data = set_test_conn_string();
	std::string path_schema = test_data_dir();
	path_schema += "employeeSchemaDescription_V3.json";
	int res = aijsondb_load_data(path_data.c_str(),path_schema.c_str());
    REQUIRE(res==0);
	REQUIRE(aijsondb_last_error().size() == 0);
}


const char* query_test1 = "var result = null;\n\n// Iterate through each employee\nfor (var i = 0; i < data.employees.length; i++) {\n    var employee = data.employees[i];\n    var projects = employee.profile.projects || [];\n    \n    // Iterate through each project of the employee\n    for (var j = 0; j < projects.length; j++) {\n        var project = projects[j];\n        \n        // Check if the project name matches\n        if (project.name === \"Incubate World-Class Schemas\") {\n            result = employee;\n            break;\n        }\n    }\n    \n    if (result !== null) {\n        break;\n    }\n};result";
const char* query_test2 = "var result = data.employees[101];result";

TEST_CASE("Test Domino query bucket object", "[domino]") {
	std::string path_data = set_test_conn_string();
	std::string path_schema = test_data_dir();
	path_schema += "employeeSchemaDescription_V3.json";
	int res = aijsondb_load_data(path_data.c_str(), path_schema.c_str());
	REQUIRE(res == 0);
	char buffer[1024];
	res = aijsondb_query(query_test1,buffer,1024);
	std::cout << "Query result: " << buffer << std::endl;
	std::string sres(buffer);
	try
	{
		jsoncons::json j = jsoncons::json::parse(sres);
		REQUIRE(j["id"]=="E00001");
	}
	catch (const std::exception& e)
	{
		std::cerr << "Failed to parse JSON: " << e.what() << std::endl;
		FAIL("JSON parsing failed");
	}
	REQUIRE(res == 0);
}


const char* query_test3 = "var result = data.employees;result";
TEST_CASE("Test Domino query bucket array", "[domino]") {
	std::string path_data = set_test_conn_string();
	std::string path_schema = test_data_dir();
	path_schema += "employeeSchemaDescription_V3.json";
	int res = aijsondb_load_data(path_data.c_str(), path_schema.c_str());
	REQUIRE(res == 0);
	const int nbuffer = 1024 * 1000;
	char* buffer= new char[nbuffer];
	res = aijsondb_query(query_test3, buffer,nbuffer);
	//std::cout << "Query result: " << buffer << std::endl;
	REQUIRE(res == 0);
	std::string sres(buffer);
	try
	{
		jsoncons::json j = jsoncons::json::parse(sres);
		REQUIRE(j.size()==201);
	}
	catch (const std::exception& e)
	{
		std::cerr << "Failed to parse JSON: " << e.what() << std::endl;
		FAIL("JSON parsing failed");
	}
	delete buffer;
}

#if false
const char* query_test4 = "var result=data.KitalisteVer_ffentlichung.length";
TEST_CASE("Test Domino query excel", "[domino]") {
	std::string path_data = test_data_dir();
	path_data += "500 KB_V3.json";
	std::string path_schema = test_data_dir();
	path_schema += "employeeSchemaDescription_V3.json";
	std::string pd = "C:/del/output_utf8.json";
	std::string ps = "C:/del/output_utf8_schema.json";
	int res = aijsondb_load_data(pd.c_str(), ps.c_str());
	REQUIRE(res == 0);
	const int nbuffer = 1024 * 1000;
	char* buffer = new char[nbuffer];
	res = aijsondb_query(query_test4, buffer, nbuffer);
	std::cout << "Query result: " << buffer << std::endl;
	REQUIRE(res == 0);
	std::string sres(buffer);
	try
	{
		jsoncons::json j = jsoncons::json::parse(sres);
		int count = j.as_integer<int>();
		REQUIRE(count == 2917);
	}
	catch (const std::exception& e)
	{
		std::cerr << "Failed to parse JSON: " << e.what() << std::endl;
		FAIL("JSON parsing failed");
	}
	delete buffer;
}
#endif

#if false
TEST_CASE("Test Domino query excel load", "[domino]") {
	IBulkImporter* o= new ExcelImporter();
	std::unique_ptr<IBulkImporter> op(o);
	register_importer(op);
	std::string path_data = test_data_dir();
	path_data += "500 KB_V3.json";
	std::string path_schema = test_data_dir();
	path_schema += "employeeSchemaDescription_V3.json";
	std::string pd = "C:/del/output2_utf8.json";
	if (std::filesystem::exists(pd))
	{
		std::filesystem::remove(pd);
	}
	std::string ps = "C:/del/output2_utf8_schema.json";
	if (std::filesystem::exists(ps))
	{
		std::filesystem::remove(ps);
	}

	std::string filename = "kitaliste-nov-2025.xlsx";
	std::string pathk="C:/NHKI/data/talktodataexcel/" + filename;
	int res = aijsondb_load_data_with_cache(pathk.c_str(),pd.c_str(), ps.c_str());
	REQUIRE(res == 0);
	const int nbuffer = 1024 * 1000;
	char* buffer = new char[nbuffer];
	res = aijsondb_query(query_test4, buffer, nbuffer);
	std::cout << "Query result: " << buffer << std::endl;
	REQUIRE(res == 0);
	std::string sres(buffer);
	try
	{
		jsoncons::json j = jsoncons::json::parse(sres);
		int count = j.as_integer<int>();
		REQUIRE(count == 2917);
	}
	catch (const std::exception& e)
	{
		std::cerr << "Failed to parse JSON: " << e.what() << std::endl;
		FAIL("JSON parsing failed");
	}
	delete buffer;
}
#endif

TEST_CASE("Test Domino No Load Data", "[domino]") {
	std::string path_data = set_test_conn_string_no();
	std::string path_schema = test_data_dir();
	path_schema += "employeeSchemaDescription_V2.json";
	int res = aijsondb_load_data(path_data.c_str(), path_schema.c_str());
	REQUIRE(res == -1);
	REQUIRE(aijsondb_last_error().size() > 0);
}

TEST_CASE("Test Domino No Load Schema", "[domino]") {
	std::string path_data = set_test_conn_string();
	std::string path_schema = test_data_dir();
	path_schema += "employeeSchemaDescription_V2X.json";
	int res = aijsondb_load_data(path_data.c_str(), path_schema.c_str());
	REQUIRE(res == -1);
	REQUIRE(aijsondb_last_error().size() > 0);
}

//bool validate_object(const std::string& bucket, jsoncons::json& jobj, jsoncons::jsonschema::json_schema<jsoncons::json>& compiled);

//void set_schema_version(jsoncons::json& schema);

TEST_CASE("Test Domino Correct Schema", "[domino]") {

	std::string path_schema = test_data_dir();
	path_schema += "employeeSchemaDescription_V2.json";
	std::ifstream bfile(path_schema, std::ios::in | std::ios::binary);
	std::ostringstream st;
	st << bfile.rdbuf(); // Ef

	std::string schema_str = st.str();
	jsoncons::json schema = jsoncons::json::parse(schema_str);
	IBackend::set_schema_version(schema);
	REQUIRE(schema["$schema"]==jsoncons::jsonschema::schema_version::draft7());
}


TEST_CASE("Test Domino Validate", "[domino]") {
	
	std::string path_data = test_data_dir();
	path_data += "test.json";
	std::ifstream afile(path_data, std::ios::in | std::ios::binary);
	std::ostringstream ss;
	ss << afile.rdbuf(); // Ef
	jsoncons::json jo = jsoncons::json::parse(ss.str());


	std::string path_schema = test_data_dir();
	path_schema += "employeeSchemaDescription_V2.json";
	std::ifstream bfile(path_schema, std::ios::in | std::ios::binary);
	std::ostringstream st;
	st << bfile.rdbuf(); // Ef

	std::string schema_str = st.str();
	jsoncons::json schema = jsoncons::json::parse(schema_str);
	IBackend::set_schema_version(schema);	


	jsoncons::jsonschema::json_schema<jsoncons::json> compiled = jsoncons::jsonschema::make_json_schema(std::move(schema));

	const char* bucket = "employees";
	jsoncons::json jso=jo[bucket][0];
	std::string last_error_message;
	bool res = IBackend::validate_object(bucket, jso, compiled,last_error_message);
	REQUIRE(res);
}


TEST_CASE("Test Domino buckets index", "[domino]") {
	std::string path_data = set_test_conn_string();
	std::string path_schema = test_data_dir();
	path_schema += "employeeSchemaDescription_V3.json";
	int res = aijsondb_load_data(path_data.c_str(), path_schema.c_str());
	REQUIRE(res == 0);
	char buffer[1024];
	std::string query = R"( 
let result=[data.employees[10].bindex,data.employees[10].eindex];
)";
	res = aijsondb_query(query.c_str(), buffer, 1024);
	std::cout << "Query result: " << buffer << std::endl;
	std::string sres(buffer);
	REQUIRE(res == 0);
	REQUIRE(sres == "[0,10]");
}



TEST_CASE("Test aijsondb query issue 4", "[domino]") {
	std::string path_data = set_test_conn_string();
	std::string path_schema = test_data_dir();
	path_schema += "employeeSchemaDescription_V3.json";
	int res = aijsondb_load_data(path_data.c_str(), path_schema.c_str());
	REQUIRE(res == 0);
	const int nbuffer = 1024 * 100;
	char buffer[nbuffer];
	std::string query = R"( 
var result = [];
for (var i = 0; i < data.employees.length; i++) {
    if (data.employees[i].name.includes("Smith")) {
        result.push(data.employees[i]);
    }
}
)";
	res = aijsondb_query(query.c_str(), buffer, nbuffer);
	REQUIRE(res == 0);
	std::string sres(buffer);
	try
	{
		jsoncons::json j = jsoncons::json::parse(sres);
		REQUIRE(j.size() == 4);
	}
	catch (const std::exception& e)
	{
		std::cerr << "Failed to parse JSON: " << e.what() << std::endl;
		FAIL("JSON parsing failed");
	}
}

/*
{'firstTry': False,
 'isOk': True,
 'answer': '{"employees": [{"eindex": 5, "bindex": 0}, {"eindex": 8, "bindex": 0}, {"eindex": 9, "bindex": 0}, {"eindex": 13, "bindex": 0}, {"eindex": 18, "bindex": 0}, {"eindex": 22, "bindex": 0}, {"eindex": 34, "bindex": 0}, {"eindex": 36, "bindex": 0}, {"eindex": 37, "bindex": 0}, {"eindex": 46, "bindex": 0}, {"eindex": 48, "bindex": 0}, {"eindex": 49, "bindex": 0}, {"eindex": 52, "bindex": 0}, {"eindex": 55, "bindex": 0}, {"eindex": 67, "bindex": 0}, {"eindex": 71, "bindex": 0}, {"eindex": 86, "bindex": 0}, {"eindex": 117, "bindex": 0}, {"eindex": 122, "bindex": 0}, {"eindex": 127, "bindex": 0}, {"eindex": 134, "bindex": 0}, {"eindex": 146, "bindex": 0}, {"eindex": 158, "bindex": 0}, {"eindex": 163, "bindex": 0}, {"eindex": 167, "bindex": 0}, {"eindex": 169, "bindex": 0}, {"eindex": 177, "bindex": 0}, {"eindex": 190, "bindex": 0}, {"eindex": 199, "bindex": 0}], "maxExperience": 10}',
 'query': '// Initialize variables\nvar result = {\n    employees: [],\n    maxExperience: 0\n};\n\n// Loop through all employees\nfor (var i = 0; i < data.employees.length; i++) {\n    var emp = data.employees[i];\n    var projects = emp.profile && emp.profile.projects ? emp.profile.projects : [];\n    \n    // Loop through all projects\n    for (var j = 0; j < projects.length; j++) {\n        var tasks = projects[j].tasks ? projects[j].tasks : [];\n        \n        // Loop through all tasks\n        for (var k = 0; k < tasks.length; k++) {\n            var assignedTo = tasks[k].assignedTo;\n            if (assignedTo && assignedTo.skills && assignedTo.skills.experience) {\n                var expYears = assignedTo.skills.experience.years;\n                \n                if (expYears > result.maxExperience) {\n                    result.maxExperience = expYears;\n                    result.employees = [emp];\n                } else if (expYears === result.maxExperience) {\n                    // Check if employee already added\n                    var exists = result.employees.some(function(e) { return e.id === emp.id; });\n                    if (!exists) {\n                        result.employees.push(emp);\n                    }\n                }\n            }\n        }\n    }\n}',
 'modelAnswer': 'Based on the query results, the following employees have the **greatest experience (10 years)**:\n\n1. **Employee at index 5**\n2. **Employee at index 8**\n3. **Employee at index 9**\n4. **Employee at index 13**\n5. **Employee at index 18**\n6. **Employee at index 22**\n7. **Employee at index 34**\n8. **Employee at index 36**\n9. **Employee at index 37**\n10. **Employee at index 46**\n11. **Employee at index 48**\n12. **Employee at index 49**\n13. **Employee at index 52**\n14. **Employee at index 55**\n15. **Employee at index 67**\n16. **Employee at index 71**\n17. **Employee at index 86**\n18. **Employee at index 117**\n19. **Employee at index 122**\n20. **Employee at index 127**\n21. **Employee at index 134**\n22. **Employee at index 146**\n23. **Employee at index 158**\n24. **Employee at index 163**\n25. **Employee at index 167**\n26. **Employee at index 169**\n27. **Employee at index 177**\n28. **Employee at index 190**\n29. **Employee at index 199**\n\nThese employees all have **10 years of experience**, which is the highest in the dataset.\n\nWould you like their names or more details?'}
*/

TEST_CASE("Test aijsondb query issue 2", "[domino]") {
	std::string path_data = set_test_conn_string();
	std::string path_schema = test_data_dir();
	path_schema += "employeeSchemaDescription_V3.json";
	int res = aijsondb_load_data(path_data.c_str(), path_schema.c_str());
	REQUIRE(res == 0);
	const int nbuffer = 1024 * 100;
	char buffer[nbuffer];
	std::string query = R"( 
// Initialize variables
var result = {
    employees: [],
    maxExperience: 0};
// Loop through all employees
for (var i = 0; i < data.employees.length; i++) {
    var emp = data.employees[i];
    var projects = emp.profile && emp.profile.projects ? emp.profile.projects : [];   
    // Loop through all projects
    for (var j = 0; j < projects.length; j++) {
        var tasks = projects[j].tasks ? projects[j].tasks : [];        
        // Loop through all tasks
        for (var k = 0; k < tasks.length; k++) {
            var assignedTo = tasks[k].assignedTo;
            if (assignedTo && assignedTo.skills && assignedTo.skills.experience) {
                var expYears = assignedTo.skills.experience.years;
                if (expYears > result.maxExperience) {
                    result.maxExperience = expYears;
                    result.employees = [emp];
                } else if (expYears === result.maxExperience) {
                    // Check if employee already added
                    var exists = result.employees.some(function(e) { return e.id === emp.id; });
                    if (!exists) {
                        result.employees.push(emp);
                    }
                }
            }
        }
    }
}
)";
	res = aijsondb_query(query.c_str(), buffer, nbuffer);
	REQUIRE(res == 0);
	std::string sres(buffer);
	try
	{
		jsoncons::json j = jsoncons::json::parse(sres);
		jsoncons::json je = j["employees"];
		REQUIRE(je.size() == 29);
		jsoncons::json jn = j["employees"][0]["name"];
		std::string name =	jn.to_string();
		REQUIRE(!name.empty());

	}
	catch (const std::exception& e)
	{
		std::cerr << "Failed to parse JSON: " << e.what() << std::endl;
		FAIL("JSON parsing failed");
	}
}


TEST_CASE("Test aijsondb query issue 1 undefined", "[domino]") {
	std::string path_data = set_test_conn_string();
	std::string path_schema = test_data_dir();
	path_schema += "employeeSchemaDescription_V3.json";
	int res = aijsondb_load_data(path_data.c_str(), path_schema.c_str());
	REQUIRE(res == 0);
	const int nbuffer = 1024 * 100;
	char buffer[nbuffer];
	std::string query = R"( 
var result = Date.ricol;
)";
	res = aijsondb_query(query.c_str(), buffer, nbuffer);
	REQUIRE(res == -1);
	std::string sres(buffer);
	REQUIRE(sres.size() > 0);
}

/*
int main(int argc, char* argv[]) {
	int res=domino_query_test();
	//int res = load_cache("C:/NHKI/dominodb/data/500 KB_V2.json");
	if(res!=0)
	{
		printf("Test failed with error code %d\n", res);
		return res;
	}
	else
	{
		printf("Test passed successfully\n");
		return 0;
	}
}
*/

TEST_CASE("Test aijsondb serialize", "[domino]") {

	JSRuntime* rt;
	JSContext* ctx;
	rt = JS_NewRuntime();
	ctx = JS_NewContext(rt);
	{
		const char* eres = "\"a\"";
		JSValue jsv = JS_Eval(ctx, eres, strlen(eres), "<result>", JS_EVAL_TYPE_GLOBAL);
		if (JS_IsException(jsv)) {
			FAIL("Failed to evaluate JavaScript expression");
			JS_FreeValue(ctx, jsv);
			JS_FreeContext(ctx);
			JS_FreeRuntime(rt);
			return;
		}
		jsoncons::json j;
		toJsonWithVirtual(ctx, jsv, j);
		std::stringstream sst;
		sst << j;
		std::cout << "Serialized JSON: " << sst.str() << std::endl;
		REQUIRE(sst.str() == "\"a\"");
		JS_FreeValue(ctx, jsv);
	}
	{
		const char* eres = "true";
		JSValue jsv = JS_Eval(ctx, eres, strlen(eres), "<result>", JS_EVAL_TYPE_GLOBAL);
		if (JS_IsException(jsv)) {
			FAIL("Failed to evaluate JavaScript expression");
			JS_FreeValue(ctx, jsv);
			JS_FreeContext(ctx);
			JS_FreeRuntime(rt);
			return;
		}
		jsoncons::json j;
		toJsonWithVirtual(ctx, jsv, j);
		std::stringstream sst;
		sst << j;
		std::cout << "Serialized JSON: " << sst.str() << std::endl;
		REQUIRE(sst.str() == eres);
		JS_FreeValue(ctx, jsv);
	}
	{
		const char* eres = "[1,2,3]";
		JSValue jsv = JS_Eval(ctx, eres, strlen(eres), "<result>", JS_EVAL_TYPE_GLOBAL);
		if (JS_IsException(jsv)) {
			FAIL("Failed to evaluate JavaScript expression");
			JS_FreeValue(ctx, jsv);
			JS_FreeContext(ctx);
			JS_FreeRuntime(rt);
			return;
		}
		jsoncons::json j;
		toJsonWithVirtual(ctx, jsv, j);
		std::stringstream sst;
		sst << j;
		std::cout << "Serialized JSON: " << sst.str() << std::endl;
		REQUIRE(sst.str() == eres);
		JS_FreeValue(ctx, jsv);
	}
	{
		const char* eres_test = "{\"a\":1}";
		const char* eres = "JSON.parse(\"{\\\"a\\\":1}\")";
		JSValue jsv = JS_Eval(ctx, eres, strlen(eres), "<result>", JS_EVAL_TYPE_GLOBAL);
		if (JS_IsException(jsv)) {
			FAIL("Failed to evaluate JavaScript expression");
			JS_FreeValue(ctx, jsv);
			JS_FreeContext(ctx);
			JS_FreeRuntime(rt);
			return;
		}
		jsoncons::json j;
		toJsonWithVirtual(ctx, jsv, j);
		std::stringstream sst;
		sst << j;
		std::cout << "Serialized JSON: " << sst.str() << std::endl;
		REQUIRE(sst.str() == "{\"a\":1}");
		JS_FreeValue(ctx, jsv);
	}
	JS_FreeContext(ctx);
	JS_FreeRuntime(rt);
}

TEST_CASE("Test aijsondb serialize complex", "[domino]") {

	JSRuntime* rt;
	JSContext* ctx;
	rt = JS_NewRuntime();
	ctx = JS_NewContext(rt);
	{
		const char* eres_test = "{\"a\":1,\"b\":{\"b1\":1.5,\"b2\":\"2022-0511\"}}";
		const char* eres = "JSON.parse(\"{\\\"a\\\":1,\\\"b\\\":{\\\"b1\\\":1.5,\\\"b2\\\":\\\"2022-0511\\\"}}\")";
		JSValue jsv = JS_Eval(ctx, eres, strlen(eres), "<result>", JS_EVAL_TYPE_GLOBAL);
		if (JS_IsException(jsv)) {
			FAIL("Failed to evaluate JavaScript expression");
			JS_FreeValue(ctx, jsv);
			JS_FreeContext(ctx);
			JS_FreeRuntime(rt);
			return;
		}
		jsoncons::json j;
		toJsonWithVirtual(ctx, jsv, j);
		std::stringstream sst;
		sst << j;
		std::cout << "Serialized JSON: " << sst.str() << std::endl;
		REQUIRE(sst.str() == eres_test);
		JS_FreeValue(ctx, jsv);
	}
	JS_FreeContext(ctx);
	JS_FreeRuntime(rt);
}

TEST_CASE("Test aijsondb serialize datetime", "[domino]") {

	JSRuntime* rt;
	JSContext* ctx;
	rt = JS_NewRuntime();
	ctx = JS_NewContext(rt);
	{
		const char* eresTest = "\"2026-04-11T08:30:00.000Z\"";
	    const char* eres = "new Date(Date.UTC(2026, 3, 11, 8, 30))";
		JSValue jsv = JS_Eval(ctx, eres, strlen(eres), "<result>", JS_EVAL_TYPE_GLOBAL);
		if (JS_IsException(jsv)) {
			FAIL("Failed to evaluate JavaScript expression");
			JS_FreeValue(ctx, jsv);
			JS_FreeContext(ctx);
			JS_FreeRuntime(rt);
			return;
		}
		jsoncons::json j;
		toJsonWithVirtual(ctx, jsv, j);
		std::stringstream sst;
		sst << j;
		std::cout << "Serialized JSON: " << sst.str() << std::endl;
		REQUIRE(sst.str() == eresTest);
		JS_FreeValue(ctx, jsv);
		
	}
	JS_FreeContext(ctx);
	JS_FreeRuntime(rt);
}

TEST_CASE("Test aijsondb serialize undefined", "[domino]") {

	JSRuntime* rt;
	JSContext* ctx;
	rt = JS_NewRuntime();
	ctx = JS_NewContext(rt);
	{
		const char* eres = "Date.nobel";
		JSValue jsv = JS_Eval(ctx, eres, strlen(eres), "<result>", JS_EVAL_TYPE_GLOBAL);
		if (JS_IsException(jsv)) {
			FAIL("Failed to evaluate JavaScript expression");
			JS_FreeValue(ctx, jsv);
			JS_FreeContext(ctx);
			JS_FreeRuntime(rt);
			return;
		}
		jsoncons::json j;
		toJsonWithVirtual(ctx, jsv, j);
		std::stringstream sst;
		sst << j;
		std::cout << "Serialized JSON: " << sst.str() << std::endl;
		REQUIRE(j.is_null());
		JS_FreeValue(ctx, jsv);

	}
	JS_FreeContext(ctx);
	JS_FreeRuntime(rt);
}

int test_mona();

/*
TEST_CASE("Test aijsondb read excel", "[domino]") {
    test_mona();
}
*/

size_t save_result(std::map<size_t, jsoncons::json>& mapj, jsoncons::json& j);
bool get_result(std::map<size_t, jsoncons::json>& mapj, size_t result_set_index, size_t index, std::string& bucket, jsoncons::json& value, bool& isArray);

TEST_CASE("Test aijsondb create result set", "[domino]") {

	std::map<size_t, jsoncons::json> mapj;
	size_t index_result_set = 0;

	JSRuntime* rt;
	JSContext* ctx;
	rt = JS_NewRuntime();
	ctx = JS_NewContext(rt);
	{
		jsoncons::json jin(jsoncons::json_array_arg);
		jin.push_back("a");
		jin.push_back("b");
		std::string eres_test;
		{
			std::stringstream sstin;
			sstin << jin;
			std::cout << "Serialized JSON: " << sstin.str() << std::endl;
			eres_test = sstin.str();
		}
		{
			jsoncons::json jin = eres_test;
			std::stringstream sstin;
			sstin << jin;
			std::cout << "Serialized JSON: " << sstin.str() << std::endl;
			eres_test = sstin.str();
		}

		std::string eres = "JSON.parse(" + eres_test + ")";
		JSValue jsv = JS_Eval(ctx, eres.c_str(), eres.size(), "<result>", JS_EVAL_TYPE_GLOBAL);
		if (JS_IsException(jsv)) {
			FAIL("Failed to evaluate JavaScript expression");
			JS_FreeValue(ctx, jsv);
			JS_FreeContext(ctx);
			JS_FreeRuntime(rt);
			return;
		}
		jsoncons::json j;
		toJsonWithVirtual(ctx, jsv, j);
		std::stringstream sst;
		sst << j;
		std::cout << "Serialized JSON: " << sst.str() << std::endl;
		//std::map<size_t, jsoncons::json> mapj;
		index_result_set = save_result(mapj, j);

		//REQUIRE(sst.str() == eres_test);
		JS_FreeValue(ctx, jsv);
	}
	JS_FreeContext(ctx);
	JS_FreeRuntime(rt);
	size_t index = 0;
	std::string bucket;
	jsoncons::json fragment;
	bool is_array = false;
	std::vector<std::string> res;
	while (get_result(mapj, index_result_set, index, bucket, fragment,is_array)) {
		std::stringstream sst2;
		sst2 << fragment;
		std::cout << "Serialized JSON: " << sst2.str() << std::endl;
		res.push_back(sst2.str());
		REQUIRE(is_array==true);
		index++;
	}
	REQUIRE(index == 2);
	REQUIRE(res[0] == "\"a\"");
	REQUIRE(res[1] == "\"b\"");
}

TEST_CASE("Test aijsondb create result set single integer", "[domino]") {

	std::map<size_t, jsoncons::json> mapj;
	size_t index_result_set = 0;

	JSRuntime* rt;
	JSContext* ctx;
	rt = JS_NewRuntime();
	ctx = JS_NewContext(rt);
	{
		jsoncons::json jin(100);
		std::string eres_test;
		{
			std::stringstream sstin;
			sstin << jin;
			std::cout << "Serialized JSON: " << sstin.str() << std::endl;
			eres_test = sstin.str();
		}
		{
			jsoncons::json jin = eres_test;
			std::stringstream sstin;
			sstin << jin;
			std::cout << "Serialized JSON: " << sstin.str() << std::endl;
			eres_test = sstin.str();
		}

		std::string eres = "JSON.parse(" + eres_test + ")";
		JSValue jsv = JS_Eval(ctx, eres.c_str(), eres.size(), "<result>", JS_EVAL_TYPE_GLOBAL);
		if (JS_IsException(jsv)) {
			FAIL("Failed to evaluate JavaScript expression");
			JS_FreeValue(ctx, jsv);
			JS_FreeContext(ctx);
			JS_FreeRuntime(rt);
			return;
		}
		jsoncons::json j;
		toJsonWithVirtual(ctx, jsv, j);
		std::stringstream sst;
		sst << j;
		std::cout << "Serialized JSON: " << sst.str() << std::endl;
		//std::map<size_t, jsoncons::json> mapj;
		index_result_set = save_result(mapj, j);

		//REQUIRE(sst.str() == eres_test);
		JS_FreeValue(ctx, jsv);
	}
	JS_FreeContext(ctx);
	JS_FreeRuntime(rt);
	size_t index = 0;
	std::string bucket;
	jsoncons::json fragment;
	bool is_array = false;
	std::vector<std::string> res;
	while (get_result(mapj, index_result_set, index, bucket, fragment, is_array)) {
		std::stringstream sst2;
		sst2 << fragment;
		std::cout << "Serialized JSON: " << sst2.str() << std::endl;
		res.push_back(sst2.str());
		index++;
	}
	REQUIRE(index == 1);
	REQUIRE(res[0] == "100");
}

TEST_CASE("Test aijsondb create result set single float", "[domino]") {

	std::map<size_t, jsoncons::json> mapj;
	size_t index_result_set = 0;

	JSRuntime* rt;
	JSContext* ctx;
	rt = JS_NewRuntime();
	ctx = JS_NewContext(rt);
	{
		jsoncons::json jin(99.9);
		std::string eres_test;
		{
			std::stringstream sstin;
			sstin << jin;
			std::cout << "Serialized JSON: " << sstin.str() << std::endl;
			eres_test = sstin.str();
		}
		{
			jsoncons::json jin = eres_test;
			std::stringstream sstin;
			sstin << jin;
			std::cout << "Serialized JSON: " << sstin.str() << std::endl;
			eres_test = sstin.str();
		}

		std::string eres = "JSON.parse(" + eres_test + ")";
		JSValue jsv = JS_Eval(ctx, eres.c_str(), eres.size(), "<result>", JS_EVAL_TYPE_GLOBAL);
		if (JS_IsException(jsv)) {
			FAIL("Failed to evaluate JavaScript expression");
			JS_FreeValue(ctx, jsv);
			JS_FreeContext(ctx);
			JS_FreeRuntime(rt);
			return;
		}
		jsoncons::json j;
		toJsonWithVirtual(ctx, jsv, j);
		std::stringstream sst;
		sst << j;
		std::cout << "Serialized JSON: " << sst.str() << std::endl;
		//std::map<size_t, jsoncons::json> mapj;
		index_result_set = save_result(mapj, j);

		//REQUIRE(sst.str() == eres_test);
		JS_FreeValue(ctx, jsv);
	}
	JS_FreeContext(ctx);
	JS_FreeRuntime(rt);
	size_t index = 0;
	std::string bucket;
	jsoncons::json fragment;
	bool is_array = false;
	std::vector<std::string> res;
	while (get_result(mapj, index_result_set, index, bucket, fragment, is_array)) {
		std::stringstream sst2;
		sst2 << fragment;
		std::cout << "Serialized JSON: " << sst2.str() << std::endl;
		res.push_back(sst2.str());
		index++;
	}
	REQUIRE(index == 1);
	REQUIRE(res[0] == "99.9");
}

TEST_CASE("Test aijsondb create result set bucket array", "[domino]") {

	std::map<size_t, jsoncons::json> mapj;
	size_t index_result_set = 0;

	JSRuntime* rt;
	JSContext* ctx;
	rt = JS_NewRuntime();
	ctx = JS_NewContext(rt);
	{
		jsoncons::json jin;
		{
			jsoncons::json jb(jsoncons::json_array_arg);
			jb.push_back("a");
			jb.push_back("b");
			jin["bucket1"] = jb;
		}
		{
			jsoncons::json jb(jsoncons::json_array_arg);
			jb.push_back("c");
			jb.push_back("d");
			jin["bucket2"] = jb;
		}
		std::string eres_test;
		{
			std::stringstream sstin;
			sstin << jin;
			std::cout << "Serialized JSON: " << sstin.str() << std::endl;
			eres_test = sstin.str();
		}
		{
			jsoncons::json jin = eres_test;
			std::stringstream sstin;
			sstin << jin;
			std::cout << "Serialized JSON: " << sstin.str() << std::endl;
			eres_test = sstin.str();
		}

		std::string eres = "JSON.parse(" + eres_test + ")";
		JSValue jsv = JS_Eval(ctx, eres.c_str(), eres.size(), "<result>", JS_EVAL_TYPE_GLOBAL);
		if (JS_IsException(jsv)) {
			FAIL("Failed to evaluate JavaScript expression");
			JS_FreeValue(ctx, jsv);
			JS_FreeContext(ctx);
			JS_FreeRuntime(rt);
			return;
		}
		jsoncons::json j;
		toJsonWithVirtual(ctx, jsv, j);
		std::stringstream sst;
		sst << j;
		std::cout << "Serialized JSON: " << sst.str() << std::endl;
		//std::map<size_t, jsoncons::json> mapj;
		index_result_set = save_result(mapj, j);

		//REQUIRE(sst.str() == eres_test);
		JS_FreeValue(ctx, jsv);
	}
	JS_FreeContext(ctx);
	JS_FreeRuntime(rt);
	size_t index = 0;
	std::string bucket;
	jsoncons::json fragment;
	bool is_array = false;
	std::vector<std::string> res;
	while (get_result(mapj, index_result_set, index, bucket, fragment, is_array)) {
		std::stringstream sst2;
		sst2 << fragment;
		std::cout << "Serialized JSON: " << sst2.str() << std::endl;
		res.push_back(sst2.str());
		REQUIRE(is_array == true);
		index++;
	}
	REQUIRE(index == 4);
	REQUIRE(res[0] == "\"a\"");
	REQUIRE(res[1] == "\"b\"");
	REQUIRE(res[2] == "\"c\"");
	REQUIRE(res[3] == "\"d\"");
}


TEST_CASE("Test Domino query bucket object result set object", "[domino]") {
	std::string path_data = set_test_conn_string();// test_data_dir();
	std::string path_schema = test_data_dir();
	path_schema += "employeeSchemaDescription_V3.json";
	int res = aijsondb_load_data(path_data.c_str(), path_schema.c_str());
	REQUIRE(res == 0);
	char buffer[1024];
	int nbuffer = 1024;
	res = aijsondb_query_result_set(query_test1);
	REQUIRE(res == 0);
	char bucket[256];
	int nbucket = 265;
	bucket[0] = '\0';
	int is_array = 0;
	int index_result = 0;
	while (aijsondb_result_set_next(res, index_result, bucket, nbucket, buffer, nbuffer, &is_array)==0)
	{
		jsoncons::json j = jsoncons::json::parse(buffer);
		REQUIRE(j["id"] == "E00001");
		REQUIRE(is_array==0);
		REQUIRE(strlen(bucket) == 0);
		index_result++;
	}
	REQUIRE(index_result == 1);
	int is_clear=aijsondb_result_set_clear(res);
	REQUIRE(is_clear == 0);
}



TEST_CASE("Test Domino query bucket object result set length", "[domino]") {
	std::string path_data = set_test_conn_string(); //test_data_dir();
	std::string path_schema = test_data_dir();
	path_schema += "employeeSchemaDescription_V3.json";
	int res = aijsondb_load_data(path_data.c_str(), path_schema.c_str());
	REQUIRE(res == 0);
	char buffer[1024];
	int nbuffer = 1024;
	res = aijsondb_query_result_set("result=data.employees.length");
	REQUIRE(res == 0);
	char bucket[256];
	int nbucket = 265;
	bucket[0] = '\0';
	int is_array = 0;
	int index_result = 0;
	while (aijsondb_result_set_next(res, index_result, bucket, nbucket, buffer, nbuffer, &is_array) == 0)
	{
		jsoncons::json j = jsoncons::json::parse(buffer);
		REQUIRE(j.as<int>()==201);
		REQUIRE(is_array == 0);
		REQUIRE(strlen(bucket) == 0);
		index_result++;
	}
	REQUIRE(index_result == 1);
	int is_clear = aijsondb_result_set_clear(res);
	REQUIRE(is_clear == 0);
}

TEST_CASE("Test Domino query bucket object result set array", "[domino]") {
	std::string path_data = set_test_conn_string();// test_data_dir();
	std::string path_schema = test_data_dir();
	path_schema += "employeeSchemaDescription_V3.json";
	int res = aijsondb_load_data(path_data.c_str(), path_schema.c_str());
	REQUIRE(res == 0);
	char buffer[1024];
	int nbuffer = 1024;
	res = aijsondb_query_result_set("result=data.employees");
	REQUIRE(res == 0);
	char bucket[256];
	int nbucket = 265;
	bucket[0] = '\0';
	int is_array = 0;
	int index_result = 0;
	while (aijsondb_result_set_next(res, index_result, bucket, nbucket, buffer, nbuffer, &is_array) == 0)
	{
		jsoncons::json j = jsoncons::json::parse(buffer);
		REQUIRE(is_array == 1);
		std::string sbucket = bucket;
		REQUIRE(sbucket.size()==0);
		index_result++;
	}
	REQUIRE(index_result == 201);
	int is_clear = aijsondb_result_set_clear(res);
	REQUIRE(is_clear == 0);
}



TEST_CASE("Test Domino query bucket object result set bucket array", "[domino]") {
	std::string path_data = set_test_conn_string(); //test_data_dir();
	std::string path_schema = test_data_dir();
	path_schema += "employeeSchemaDescription_V3.json";
	int res = aijsondb_load_data(path_data.c_str(), path_schema.c_str());
	REQUIRE(res == 0);
	char buffer[1024];
	int nbuffer = 1024;
	res = aijsondb_query_result_set("result={\"x\":data.employees}");
	REQUIRE(res == 0);
	char bucket[256];
	int nbucket = 265;
	bucket[0] = '\0';
	int is_array = 0;
	int index_result = 0;
	while (aijsondb_result_set_next(res, index_result, bucket, nbucket, buffer, nbuffer, &is_array) == 0)
	{
		jsoncons::json j = jsoncons::json::parse(buffer);
		REQUIRE(is_array == 1);
		std::string sbucket = bucket;
		REQUIRE(sbucket == "x");
		index_result++;
	}
	REQUIRE(index_result == 201);
	int is_clear = aijsondb_result_set_clear(res);
	REQUIRE(is_clear == 0);
}

TEST_CASE("Test Domino query bucket object result set emty array", "[domino]") {
	std::string path_data = set_test_conn_string(); //test_data_dir();
	std::string path_schema = test_data_dir();
	path_schema += "employeeSchemaDescription_V3.json";
	int res = aijsondb_load_data(path_data.c_str(), path_schema.c_str());
	REQUIRE(res == 0);
	char buffer[1024];
	int nbuffer = 1024;
	res = aijsondb_query_result_set("result=[]");
	REQUIRE(res == -2);
	int is_clear = aijsondb_result_set_clear(res);
	REQUIRE(is_clear == 0);
	res = aijsondb_query_result_set("result={}");
	REQUIRE(res == -3);
	is_clear = aijsondb_result_set_clear(res);
	REQUIRE(is_clear == 0);
}

#if FALSE
TEST_CASE("testbe_json", "[domino]") {
	std::string path_data = test_data_dir();
	path_data += "500 KB_V3.json";
	std::string path_schema = test_data_dir();
	path_schema += "employeeSchemaDescription_V3.json";
	IBackend* ba = new BackendJsonFile(path_data);
	REQUIRE(ba->db_exists(path_data) == true);
	//delete ba;
	//int res = aijsondb_load_data(path_data.c_str(), path_schema.c_str());
}

TEST_CASE("testbe_couch", "[domino]") {
	std::string path_data = test_data_dir();
	path_data += "500 KB_V3.json";
	std::string path_schema = test_data_dir();
	path_schema += "employeeSchemaDescription_V3.json";
	IBackend* ba = new BackendCouch("http://admin:Tika.Es65@localhost:5984", "company");
	bool isex=ba->db_exists("company");
	REQUIRE(isex == true);
	delete ba;
	//int res = aijsondb_load_data(path_data.c_str(), path_schema.c_str());
}


TEST_CASE("testbe_couch_init", "[domino]") {
	std::string path_data = test_data_dir();
	path_data += "500 KB_V3.json";
	std::string path_schema = test_data_dir();
	path_schema += "employeeSchemaDescription_V3.json";
	IBackend* ba = new BackendCouch("http://admin:Tika.Es65@localhost:5984", "company");

	std::ifstream file(path_schema, std::ios::in | std::ios::binary);
	std::ostringstream ss;
	ss << file.rdbuf(); // Efficiently copies the entire buffer
	ba->jobject_cache_schema = ss.str();

	int ret = ba->db_init();
	REQUIRE( ret == 0);
	delete ba;
	//int res = aijsondb_load_data(path_data.c_str(), path_schema.c_str());
}

TEST_CASE("testbe_couch_count", "[domino]") {
	std::string path_schema = test_data_dir();
	path_schema += "employeeSchemaDescription_V3.json";
	IBackend* ba = new BackendCouch("http://admin:Tika.Es65@localhost:5984", "company");

	std::ifstream file(path_schema, std::ios::in | std::ios::binary);
	std::ostringstream ss;
	ss << file.rdbuf(); // Efficiently copies the entire buffer
	ba->jobject_cache_schema = ss.str();

	int ret = ba->db_init();
	REQUIRE(ret == 0);
	int res=ba->db_bucket_count("employees");
	REQUIRE(res == 201);
	bool isOK = false;
	auto res100 = ba->db_bucket_get("employees",100,isOK);
	std::cout << res100 << std::endl;
	auto res100_2 = ba->db_bucket_get("employees", 100,isOK);
	std::cout << res100_2 << std::endl;
	delete ba;
	//int res = aijsondb_load_data(path_data.c_str(), path_schema.c_str());
}

TEST_CASE("test_dbbe_file", "[domino]") {
	std::string path_data = test_data_dir();
	path_data += "500 KB_V3.json";
	std::string path_schema = test_data_dir();
	path_schema += "employeeSchemaDescription_V3.json";
	IBackend* ba = new BackendJsonFile(path_data);
	int ret=DB_BE::aijsondb_load_data(ba, path_schema.c_str());
	REQUIRE(ret == 0);
	//delete ba;
	//int res = aijsondb_load_data(path_data.c_str(), path_schema.c_str());
}

TEST_CASE("test_dbbe_couch", "[domino]") {
	std::string path_data = test_data_dir();
	path_data += "500 KB_V3.json";
	std::string path_schema = test_data_dir();
	path_schema += "employeeSchemaDescription_V3.json";
	IBackend * ba = new BackendCouch("http://admin:Tika.Es65@localhost:5984", "company");
	int ret = DB_BE::aijsondb_load_data(ba, path_schema.c_str());
	REQUIRE(ret == 0);
	//delete ba;
	//int res = aijsondb_load_data(path_data.c_str(), path_schema.c_str());
}

TEST_CASE("test_dbbe_couch_query", "[domino]") {
	std::string path_schema = test_data_dir();
	path_schema += "employeeSchemaDescription_V3.json";
	IBackend* ba = new BackendCouch("http://admin:Tika.Es65@localhost:5984", "company");
	int ret = DB_BE::aijsondb_load_data(ba, path_schema.c_str());
	REQUIRE(ret == 0);
	const int nbuff = 10 * 1024;
	char buff[nbuff];
	DB_BE::aijsondb_query("var result=data.employees.length;", buff, nbuff);
	std::cout << buff << std::endl;
	//delete ba;
	//int res = aijsondb_load_data(path_data.c_str(), path_schema.c_str());
}

TEST_CASE("test_dbbe_couch_query_bo", "[domino]") {
	std::string path_schema = test_data_dir();
	path_schema += "employeeSchemaDescription_V3.json";
	IBackend* ba = new BackendCouch("http://admin:Tika.Es65@localhost:5984", "company");
	int res = DB_BE::aijsondb_load_data(ba, path_schema.c_str());
	REQUIRE(res == 0);
	char buffer[1024];
	res = DB_BE::aijsondb_query(query_test1, buffer, 1024);
	std::cout << "Query result: " << buffer << std::endl;
	std::string sres(buffer);
	try
	{
		jsoncons::json j = jsoncons::json::parse(sres);
		REQUIRE(j["id"] == "E00001");
	}
	catch (const std::exception& e)
	{
		std::cerr << "Failed to parse JSON: " << e.what() << std::endl;
		FAIL("JSON parsing failed");
	}
	REQUIRE(res == 0);
}

TEST_CASE("test_dbbe_couch_query_connection_string_bo", "[domino]") {
	std::string path_schema = test_data_dir();
	path_schema += "employeeSchemaDescription_V3.json";
	int res = DB_BE::aijsondb_load_data("CouchDB http://admin:Tika.Es65@localhost:5984/company", path_schema.c_str());
	REQUIRE(res == 0);
	char buffer[1024];
	res = DB_BE::aijsondb_query(query_test1, buffer, 1024);
	std::cout << "Query result: " << buffer << std::endl;
	std::string sres(buffer);
	try
	{
		jsoncons::json j = jsoncons::json::parse(sres);
		REQUIRE(j["id"] == "E00001");
	}
	catch (const std::exception& e)
	{
		std::cerr << "Failed to parse JSON: " << e.what() << std::endl;
		FAIL("JSON parsing failed");
	}
	REQUIRE(res == 0);
}

TEST_CASE("test_dbbe_file_query_connection_string_bo", "[domino]") {
	std::string path_data = test_data_dir();
	path_data += "500 KB_V3.json";
	std::string path_schema = test_data_dir();
	path_schema += "employeeSchemaDescription_V3.json";
	int res = DB_BE::aijsondb_load_data(path_data.c_str(), path_schema.c_str());
	REQUIRE(res == 0);
	char buffer[1024];
	res = DB_BE::aijsondb_query(query_test1, buffer, 1024);
	std::cout << "Query result: " << buffer << std::endl;
	std::string sres(buffer);
	try
	{
		jsoncons::json j = jsoncons::json::parse(sres);
		REQUIRE(j["id"] == "E00001");
	}
	catch (const std::exception& e)
	{
		std::cerr << "Failed to parse JSON: " << e.what() << std::endl;
		FAIL("JSON parsing failed");
	}
	REQUIRE(res == 0);
}

TEST_CASE("Test Domino query bucket object result set object new", "[domino]") {
	using namespace DB_BE;
	std::string path_data = test_data_dir();
	path_data += "500 KB_V3.json";
	std::string path_schema = test_data_dir();
	path_schema += "employeeSchemaDescription_V3.json";
	int res = DB_BE::aijsondb_load_data(path_data.c_str(), path_schema.c_str());
	REQUIRE(res == 0);
	char buffer[1024];
	int nbuffer = 1024;
	res = DB_BE::aijsondb_query_result_set(query_test1);
	REQUIRE(res == 0);
	char bucket[256];
	int nbucket = 265;
	bucket[0] = '\0';
	int is_array = 0;
	int index_result = 0;
	while (DB_BE::aijsondb_result_set_next(res, index_result, bucket, nbucket, buffer, nbuffer, &is_array) == 0)
	{
		jsoncons::json j = jsoncons::json::parse(buffer);
		REQUIRE(j["id"] == "E00001");
		REQUIRE(is_array == 0);
		REQUIRE(strlen(bucket) == 0);
		index_result++;
	}
	REQUIRE(index_result == 1);
	int is_clear = DB_BE::aijsondb_result_set_clear(res);
	REQUIRE(is_clear == 0);
}
#endif