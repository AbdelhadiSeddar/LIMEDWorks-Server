# LIMEDWorks API Server
## *Table of contents*
*  [What is this?](#What-is-this?)
*  [Installation](#Installation)
    *  [Prequesites](#Prequesites)
    *  [Installation Steps](#Installation-Steps)
    *  [Installation Locations](#Installation-Locations)
    *  [Reverse Proxy](#Reverse-Proxy)
*  [Getting Started](#Getting-Started)
    *  [Controlling the Service](#Controlling-the-Service)
    *  [Calling the binary](#Calling-the-binary)
    *  [Configuring the server](#Configuring-the-server)
*  [Using The API](#)
    *  [Structure an API Call](#)
    *  [Handle Responses](#)
    *  [Possible Errors](#)
*  [API Calls](#api-calls)
    * [GET](#get)
    * [POST](#post)
    * [CHECK](#check)
    * [FETCH](#fetch)
    * [OPTIONS](#options)
    * [UPDATE](#UPDATE)
      * [Updating Equipe](#updating-equipe)
      * [Updating Membre](#updating-membre)
      * [Updating Productions (or Application Publications)](#updating-productions-or-application-publications)
*  [Author](#Author)
## What is this?
This is a API server for the LIMEDWorks Website for LIMED Work.

## Installation
⚠`Warning`: This is only tested on Debian 12 x86_64 platform. no gurantee on other distros/platforms. \
⚠`Warning`: No Support for Windows
### Prequesites 
*  Database
    * [PostgreSQL 16.2](https://www.postgresql.org/download) (Please Connect to an empty Databse if you're first time installing).
*  Build tools
    *  Clang >= 14.0.6 ( Compiled with Debian 12 on x86_64 & amd64 )
*  Libraries
    *  [~~libsnf >= 0.0.1-alpha~~ (Contact @AbdelhadiSeddar)](https://github.com/AbdelhadiSeddar/SNF)
    *  [libpq-dev == 16.2-2+b1 ](https://www.postgresql.org/download)
### Installation Steps
*  `Note`: Must be executed as a preveliged user ( use sudo )
```c
  make install
```
Wait for Compilation to finish and then start the server ( See [Getting Started](#Getting-Started) )
### Installation Locations
*  `Binary Files`:
```path
  /usr/bin/LWAS
  /usr/bin/lwas
```
* `Temporary Files`:
```path
  /var/tmp/LWAS/
```
*  `Configuration file`: ( Server must be executed at least once for it to be generated )
```path
  /etc/LWAS.conf
```
### Reverse Proxy
This is how to set up the Reverse Proxy in Nginx
*   Nginx:
     *   `<PUBLIC URL>`: Url that you would to port forward to.
     *   `<HOST URL>`: URL where the LIMEDWorks API Server is hosted on
     *   `<PORT>`: Port of the LIMEDWorks API Server.
   
Create a new file in `/etc/nginx/sites-enabled/` called `LWAS.conf` and write the following
```Nginx Config
server {
    server_name <PUBLIC URL>;
    listen 80;
    location / {
        proxy_set_header X-Forwarded-For $proxy_add_x_forwarded_for;
        proxy_set_header Host $host;
        proxy_pass http://<HOST URL>:<PORT>;
        proxy_http_version 1.1;
        proxy_set_header Upgrade $http_upgrade;
        proxy_set_header Connection keep-alive;
        proxy_cache_bypass $http_upgrade;
        proxy_buffering off;
        proxy_buffer_size   4k;
        proxy_buffers       16 4k;
    }
}
```
## Getting Started
LIMEDWorks API-Server can be Run as a Service or from the binary directly, it is recommended to call the bainary in the first time execution for it to generate the default config file and then proceed however you like.
### Controlling the Service
*  `Note`: Must be executed as a preveliged user ( use sudo )
*  Start the service:
```bash
  systemctl start LWAS
```
*  Stopping the service:
```bash
  systemctl stop LWAS
```
*  Restarting the service:
```bash
  systemctl restart LWAS
```
*  Checking the service:
```bash
  systemctl status LWAS
```
### Calling the binary
the binary was copied into a path that is usually present in the `PATH` variable 
so it would be callable with:
```bash
  LWAS <arguments>
```
or 
```bash
  lwas <arguments>
```
*   Possible Arguments
     *   `--debug` `-d`  Allows the API Server to be run at Debug mode. meaning all authentification system will be down.

### Configuring the server
The configuration is written in json format.
*  Variables
    *  `Frontend URL`: Set's the front end's URL, this is due to CORS, and for security reason, making sure the api isnt used outside where it is supposed to. `default: abdelahdiseddar.my.to`
    *  `API-Server Port`: Set's the API server's port number to connect to. `default: 3414`
    *  `API-Server Max Queue`: Sets the maximum amount of connections that would wait to be accepted ( if it overflows, those extra connections will get ECONNREFUSED (according to [listen(2)](https://man7.org/linux/man-pages/man2/listen.2.html) this variable will passed as backlog when calling listen(2) ) `default: 1000`
    *  `API-Server Max Allowed Threads`:(Must be >= 3) Sets the maximum amount of threads to be created ( Each thread will handle an http request ) `default: 4`
    *  `Max Logins`:(Must be >= 200 ) Sets the Maximum Allowed Logins at once `default: 200`
    *  `Database URL`: `PostgresSQL` DBMS's URL `default: postgres-db`
    *  `Database Port`:  `PostgresSQL` DBMS's URL Port `default: 5433`
    *  `Database Name`: Database's name in the  `PostgresSQL` DBMS. `default: LIMEDWorks`
    *  `Database Username`: `PostgresSQL` DBMS's username that has been granted permission in the `public` Schema to create, alter and insert. `default: CLIENT`
    *  `Database Password`: `PostgresSQL` DBMS's password ( for given username ) `default: PASSWORD`
  
*  Default Config `/etc/LWAS.conf`
```json
{
        "Frontend URL":      "abdelhadiseddar.my.to",
        "API-Server Port":      3414,
        "API-Server Max Queue": 1000,
        "API-Server Max Allowed Threads":       4,
        "Max Logins":   200,
        "Database URL": "postgres-db",
        "Database Port":        5433,
        "Database Name":        "LIMEDWorks",
        "Database Username":    "CLIENT",
        "Database Password":    "PASSWORD"
}
```
# Using The API
## Structure an API Call

## Handle Responses

## Possible Errors

# API Calls
* `Note 1`: Variables/Actions marked by `*` means they require an administrative login. \
* `Note 2`: \
-Variables Marked with `#` means that they're Required. ( The Required ones will be used for Search depending on context, the rest are the values to be updated, searched or Checked with). \
-Variables Marked with `#(COND)` means that they're Required on certain a condition that would be explained in the place of `COND`
* `Note 3`: If you are using a variable that is inside a condition, then the condition variable Must be defined with the corresponding value 
## GET
### Getting Some Server Info
* `URL Path`:  /server_info
* `Method`: GET
* `Valid Request Response`: 
  * `Status`: 200 OK
  * `Body`:
  ```json
  {
  	"status": "OK",
  	"MAX_THREADS": 4,
  	"DATABASE": "Initialized"
  }
  ```
## POST
## CHECK
## FETCH
## OPTIONS
### Info
This Method will be used only to handle CORS and respond with a valid response.
## UPDATE
### Updating Equipe`*`
* `URL Path`:  /equipe
* `Method`: UPDATE
* `Body Format`:
```json
{
	"auth"# : String, 
	"numEqp"# : Number,
	"newnumEqp": Number,
	"chefEqp" : Number,
	"intituleEqp" : String,
	"acronyme": String,
	"domaine": String
}
```
* `Valid Request Response`: 
  * `Status`: 200 OK
  * `Body`:
  ```json
  {
  	"status":	"OK"
  }
  ```
### Updating Membre
⚠`Warning`: If the member id linked to the "auth" key doesn't match with "idM", the request will be rejected, and wil return an error with errcode `"ERR_AUTHTOKEN_NO_PERMISSION"`
* `URL Path`:  /membre
* `Method`: UPDATE
* `Body Format`:
```json
{
	"auth"# : String,
	"idM"# : Number,
	"nomM": String,
	"prenomM": String,
	"grade": String,
	"valide"* : Boolean,
	"supprime"* : Boolean,
	"emailM": String,
	"mdps"#(Required Only if "newmdps" is included ): String,
	"newmdps": String
}
```
* `Valid Request Response`: 
  * `Status`: 200 OK
  * `Body`:
  ```json
  {
  	"status":	"OK"
  }
  ```
### Updating Productions (or Application Publications)
⚠`Warning`: If the member id linked to the "auth" key doesn't match with any of the contributors of the production, the request will be rejected, and wil return an error with errcode `ERR_AUTHTOKEN_NO_PERMISSION`
* `URL Path`:  /publie
* `Method`: UPDATE
* `Body Format`:
```json
{
	"auth"# : String,
	"idProd"# : String,
	"ident": String,
	"supprimer": Boolean,
	"typeProd"#(See 'Note 3' in API Calls): One of {"chapitre", "communication", "publication", "ouvrage"},
	//Start if// "typeProd" : "chapitre"
		"intituleChap": String,
		"editionChap": Stirng,
		"lieuPublicationChap": String,
		"volumeChap": String,
		"datePublicationChap": "DD-MM-YYYY",
		"intervalPagesChap": String,
	//End if//
	//Start if// "typeProd" : "communication"
		"titreCom": String,
		"titreManifestation": String,
		"dateComDeb": "DD-MM-YYYY",
		"dateComFin": "DD-MM-YYYY",
		"lieu": String,
		"typeCom": String,
	//End if//
	//Start if// "typeProd" : "publication"
		"titrePub":  String,
		"titreJournal": String,
		"volumePub":  String,
		"intervalPagesPub": String,
		"numPage": String,
		"datePub": "DD-MM-YYYY",
		"typePub": String,
	//End if//
	//Start if// "typeProd" : "ouvrage"
		"intituleOuv": String,
		"editionOuv": String,
		"lieuOuv": String,
		"volumeOuv": String,
		"datePublicationOuv":   "DD-MM-YYYY",
		"nbrPages": Number,
	//End if//
}
```
* `Valid Request Response`: 
  * `Status`: 200 OK
  * `Body`:
  ```json
  {
  	"status":	"OK"
  }			
  ```
## Author
-  This Part of the **LIMEDWorks** Project ( the API-Server ) is authored/maintained by [**Abdelhadi Seddar**](https://github.com/AbdelhadiSeddar).
