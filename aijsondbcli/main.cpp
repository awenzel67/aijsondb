/* File generated automatically by the QuickJS-ng compiler. */

#include "aijsondblibbe.h"
#include "../aijsondbexcel/aijsondbimportexcelplus.h"
#include <stdio.h>
#include "../third_party/cli11/CLI11.hpp"
#include <chrono>

using namespace DB_BE;

int main(int argc, char **argv)
{
    IBulkImporter* o = new ExcelImporterPlus();
    std::unique_ptr<IBulkImporter> op(o);
    register_importer(op);

    CLI::App app{ "query json data conforming to a schema, using JavaScript. The query is executed in a secure sandbox." };
    argv = app.ensure_utf8(argv);

    std::string database = "";
    app.add_option("-d,--database", database, "path to json data file");
	std::string schema = "";    
    app.add_option("-s,--schema", schema, "path to json schema file");
    std::string import = "";
    app.add_option("-i,--import", import, "path to the xlsx file to import (optional)");
    bool import_only=false;
    app.add_flag("--import-only",import_only, "program is cloased after import");

    std::string query = "";
    app.add_option("query", query, "query to execute (in quotes, e.g. \"var result = data.employees.length\"");
    CLI11_PARSE(app, argc, argv);
    
    if (database.empty())
    {
        printf("Please provide a data file path using -d or --database option.\n");
        return 1;
    }
    if(schema.empty())
    {
        printf("Please provide a schema file path using -s or --schema option.\n");
        return 1;
	}

    if (!import_only)
    {
        if (query.empty())
        {
            printf("Please provide a query to execute.\n");
            return 1;
        }
    }

 
  auto start = std::chrono::steady_clock::now();
  int iload = 0;
  if (import.empty())
  {

      iload=aijsondb_load_data(database.c_str(), schema.c_str());
  }
  else
  {
      iload=aijsondb_load_data_with_cache(import.c_str(),database.c_str(), schema.c_str());
  }
  auto init = std::chrono::steady_clock::now();
  auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(init - start).count();
  std::cout << "Init: " << elapsed << "s" << std::endl;
  
  if(iload!=0)
  {
    std::string err=aijsondb_last_error();
    printf(err.c_str());
    return 1;
  }

  if (import_only)
  {
      return 0;
  }

  const int nbuffer = 1024*10;
  char buffer[nbuffer];
  auto query_start = std::chrono::steady_clock::now();
  aijsondb_query(query.c_str(), buffer, nbuffer);
  auto end = std::chrono::steady_clock::now();
  elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(end-query_start).count();
  std::cout << "Query: " << elapsed << "ms" << std::endl; 
  elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(end-start).count();
  std::cout << "Total: " << elapsed << "ms" << std::endl;
  printf("%s", buffer);
  return 0;
}

/*
./dominodbcli.exe -d "../../data/500 KB_V2.json" -s "../../data/employeeSchemaDescription_V2.json" "var result=data.employees.length;"
*/