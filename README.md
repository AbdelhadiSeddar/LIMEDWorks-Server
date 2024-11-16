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
      * [Getting Some Server Info](#getting-some-server-info)
      * [Getting a generated PDF](#getting-a-generated-pdf)
    * [POST](#post)
    * [CHECK](#check)
      * [Checking AUTH Token](#checking-auth-token)
      * [Checking Password](#checking-password)
      * [Checking if is an Admin](#checking-if-is-an-admin)
    * [FETCH](#fetch)
      * [Logging In](#logging-in)
      * [Fetching Equipe(s)](#fetching-equipes)
      * [Fetching Membre(s)](#fetching-membres)
      * [Fetching Production(s)](#fetching-productions)
	  * [Fetching list of generated PDFs](#fetching-list-of-generated-pdfs)
	  * [Fetching list of years with publications](#fetching-list-of-years-with-publications)
	  * [Generate the PDF](#generate-the-pdf)
    * [OPTIONS](#options)
      * [About](#about)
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
	*  [wkhtmltopdf == 0.12.6 ](https://wkhtmltopdf.org/downloads.html)
*  Libraries
    *  [libsnf >= 0.0.2-alpha](https://github.com/AbdelhadiSeddar/SNF)
    *  [libpq-dev == 16.2-2+b1 ](https://www.postgresql.org/download)
### Installation Steps
*  `Note`: Must be executed as a preveliged user ( use sudo )
```bash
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
    *  `Frontend URL`: Set's the front end's URL, this is due to CORS, and for security reason, making sure the api isnt used outside where it is supposed to. `default: api.abdelhadiseddar.com`
    *  `API-Server Port`: Set's the API server's port number to connect to. `default: 3414`
    *  `API-Server Max Queue`: Sets the maximum amount of connections that would wait to be accepted ( if it overflows, those extra connections will get ECONNREFUSED (according to [listen(2)](https://man7.org/linux/man-pages/man2/listen.2.html) this variable will passed as backlog when calling listen(2) ) `default: 1000`
    *  `API-Server Max Allowed Threads`:(Must be >= 3) Sets the maximum amount of threads to be created ( Each thread will handle an http request ) `default: 4`
    *  `Max Logins`:(Must be >= 200 ) Sets the Maximum Allowed Logins at once `default: 200`
    *  `Database URL`: `PostgresSQL` DBMS's URL `default: postgres-db`
    *  `Database Port`:  `PostgresSQL` DBMS's URL Port `default: 5432`
    *  `Database Name`: Database's name in the  `PostgresSQL` DBMS. `default: LIMEDWorks`
    *  `Database Username`: `PostgresSQL` DBMS's username that has been granted permission in the `public` Schema to create, alter and insert. `default: CLIENT`
    *  `Database Password`: `PostgresSQL` DBMS's password ( for given username ) `default: PASSWORD`
	*  `PDF Title`: The title for the generated pdf's (without extension), it must'nt contain any whitespaces `default: Productions-Scientifiques`
	> [!NOTE]
	> PDF Title must not have an `_` character or it will fail launching
  
*  Default Config `/etc/LWAS.conf`
```json
{
        "Frontend URL":      "api.abdelhadiseddar.com",
        "API-Server Port":      3414,
        "API-Server Max Queue": 1000,
        "API-Server Max Allowed Threads":       4,
        "Max Logins":   200,
        "Database URL": "postgres-db",
        "Database Port":        5432,
        "Database Name":        "LIMEDWorks",
        "Database Username":    "CLIENT",
        "Database Password":    "PASSWORD",
		"PDF Title":	"Productions-Scientifiques"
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
### Getting a generated PDF
* `URL Path`:  /pdf/<Auth (Must be Ignored if in debug mode)>/<PDF_Filename>
* `Method`: GET
* `Valid Request Response`: 
  * `Status`: 200 OK
  * `Body`: PDF
## POST
## CHECK
### Checking Auth Token
* `URL Path`:  /auth
* `Method`: CHECK
* `Body Format`:
```json
{
	"auth"# : String,
}
```
* `Valid Request Response`: 
  * `Status`: 200 OK
  * `Body Format`:
  ```json
  {
  	"status":	"OK",,
  	"admin" : Boolean,
	//Start if// "admin" : false
  	"info" : {
  		"idPers": Number,
  		"numEqp": Number,
  		"nomM": String,
  		"prenomM": String,
  		"grade": String,
  		"emailM": String,
  	}
	//End if//
  }
  ```
### Checking password
* `URL Path`:  /mdps
* `Method`: CHECK
* `Body Format`:
```json
{
	"auth"# : String,
	"mdps"# : String
}
```
* `Valid Request Response`: 
  * `Status`: 200 OK
  * `Body Format`:
  ```json
  {
  	"status":	"OK",
  	"valid" : Boolean
  }
  ```
### Checking if is an admin
* `URL Path`:  /isadmin
* `Method`: CHECK
* `Body Format`:
```json
{
	"auth"# : String,
}
```
* `Valid Request Response`: 
  * `Status`: 200 OK
  * `Body Format`:
  ```json
  {
  	"status":	"OK",
  	"admin" : Boolean
  }
  ```
## FETCH
### Logging-In
* `URL Path`:  /login
* `Method`: FETCH
* `Body Format`:
```json
{
	"email"# : String,
	"mdps"# : String
}
```
* `Valid Request Response`: 
  * `Status`: 200 OK
  * `Body Format`:
  ```json
  {
  	"status":	"OK",
  	"login" : Boolean,
  	//Start if// "login" : true
  	"admin" : Boolean,
  	"auth": String,
  		//Start if// "admin" : false
  		"info" : {
  			"idPers": Number,
  			"numEqp": Number,
  			"nomM": String,
  			"prenomM": String,
  			"grade": String,
  			"emailM": String,
  		}
		//End if//
  	//End if//
  }
  ```
### Fetching Equipe(s)
* `URL Path`:  /equipe
* `Method`: FETCH
* `Body Format`:
```json
{
	"auth"# : String, 
	"numEqp" : [ Number ], //Note: Assuming there is no other variables, an empty array will also fetch every "equipe"
	"chefEqp" : Number,
	"intituleEqp" : String,
	"acronyme": String,
	"domaine": String
}
```
* `Valid Request Response`: 
  * `Status`: 200 OK
  * `Body Format`:
  ```json
  {
  	"status":	"OK",
  	"equipes": [
  	  { 
  		"numEqp":	Number,
  		"intituleEqp":	String,
  		"chefEqp":	Number,
  		"acronyme":	String,
  		"domaine":	String
  	  }, 
  	  .
  	  .
  	],
  }
  ```
### Fetching Membre(s)
* `URL Path`:  /membre
* `Method`: FETCH
* `Body Format`:
```json
{
	"auth"# : String, 
	"idM": String,
	"numEqp": Number,
	"valide": Boolean,
	"supprime": Bolean,
	"grade": String,
	"nomM" : String,
	"prenomM" : String,
	"emailM": String,
}
```
* `Valid Request Response`: 
  * `Status`: 200 OK
  * `Body Format`:
  ```json
  {
  	"status":	"OK",
  	"membres": [
  	  { 
  		"idPers":	Number,
  		"numEqp":	Number,
  		"nomM":	String,
  		"prenomM":	String,
  		"grade":	String,
  		"emailM":	String
  	  }, 
  	  .
  	  .
  	],
  }
  ```
### Fetching Production(s)
* `URL Path`:  /publie
* `Method`: FETCH
* `Body Format`:
```json
{
	"auth"# : String,
	"idProds" : [ String ],
	"idMs" : [ Number ],
	"idents" : [ String Array ],
	"DateA" : String,
	"DateB" : String, // if Date A isnt given, Date B is ignored ( For more info about Date A & B See note below )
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
  * `Body Format`:
  ```json
  {
  	"status":	"OK",
  	"productions":	[
			{
  		"idProd":	String,
  		"idMs":	[ [Number(id), String(nom), String(prenom)], .. ],
  		"externes": [ [String(nom), String(prenom)], ... ],
  		"Date":	"DD-MM-YYYY",
  		"supprimer":	Boolean,
  		"ident":	String,
  		"typeprod":	One of {chapitre, communication, publication, ouvrage},
  		//Start if// "typeProd" : "ouvrage"
  		"intituleOuv":	String,
  		"editionOuv":	String,
  		"lieuOuv":	String,
  		"volumeOuv":	String,
  		"dateOuv":	String,
  		"npages":	Number,
  		//End if//
			//Start if// "typeProd" : "chapitre"
  		"intituleChap":	String,
  		"editionChap":	String,
  		"lieuChap":	String,
  		"volumeChap":	String,
  		"dateChap":	String,
  		"intervalPagesChap":	String,
  		// EndIf
  		//Start if// "typeProd" : "publication"
  		"titrePub":	String,
  		"titreJournal":	String,
  		"numPage":	String,
  		"volumePub":	String,
  		"intervalPagesPub":	String,
  		"datePub":	String,
  		"typePub": String,
  		// EndIf
  		//Start if// "typeProd" : "communication"
  		"titreCom":	String,
  		"titreManifestation":	String,
  		"dateComDeb":	String,
  		"dateComFin":	String,
  		"lieuCom":	String,
  		"typeCom":	String
  		// EndIf
  		}
  		,
  		.
  		.
  	]
  }
  ```
### Fetching list of generated PDFs*
* `URL Path`:  /list_pdf
* `Method`: FETCH
* `Body Format`:
```json
{
	"auth"# : String,
}
```
* `Valid Request Response`: 
  * `Status`: 200 OK
  * `Body Format`:
  ```json
  {
  	"status":	"OK",
  	"Files": [
  	  { 
  		"Gen Time": String, /// (DD-MM-YYYY@hh-mm-ss)
  		"Name":	String,
  		"Size":	Number (in Bytes),
		"Year": String 
  	  }, 
  	  .
  	  .
  	],
  }
  ```
### Fetching list of years with publications*
* `URL Path`:  /list_years
* `Method`: FETCH
* `Body Format`:
```json
{
	"auth"# : String,
}
```
* `Valid Request Response`: 
  * `Status`: 200 OK
  * `Body Format`:
  ```json
  {
  	"status":	"OK",
  	"Years": [Number, ..]
  }
  ```
### Generate the PDF*
* `URL Path`:  /generate_canvas
* `Method`: FETCH
* `Body Format`:
```json
{
	"auth"# : String,
	"year":	Number
}
```
* `Valid Request Response`: 
  * `Status`: 200 OK
  * `Body Format`:
  ```json
  {
  	"status":	"OK",
  	"Result": String,
  	"Filename": (Exists Only if Result == "Generation Succeded"): String
  }
  ```
## OPTIONS
### About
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
⚠`Warning`: If the member id linked to the "auth" key doesn't match with "idM", the request will be rejected, and wil return an error with errcode `ERR_AUTHTOKEN_NO_PERMISSION` </br>
ℹ `Note`: If you wanna update the admin, you must login as the admin, and set `idM` = -1 and set `mdps` & `newmdps` values 
* `URL Path`:  /membre
* `Method`: UPDATE
* `Body Format`:
```json
{
	"auth"# : String,
	"idM"# : Number,
	"numEqp" : String,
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
