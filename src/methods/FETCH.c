#include "FETCH.h"
#include "../auth.h"
#include "../lib/tinydir.h"
#include "../db/postgres.h"
#include "../gen/gen_canva_html.h"
#include "../gen/gen_canva_pdf.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

cJSON *FETCH_login(int *status, REQUEST *Rqst)
{
  cJSON *root = handler_generateValidationJSON();
  cJSON *arg;
  char *expected;

  CheckStringExistance("email")
  char *email = cJSON_GetStringValue(arg);

  CheckStringExistance("mdps")
  char *mdps = cJSON_GetStringValue(arg);

  int n = 0;
  PERSONNE ** l = NULL;

  int re = db_pg_get_membre(
    &n, 
    &l, 
    NULL, 
    -1, 
    -1, 
    0,
    -2, 
    NULL, 
    NULL, 
    NULL, 
    email, 
    mdps);
  if(!email) free(email);
  if(!mdps) free(mdps);
  if(!n)
    goto skip;
  CheckDBReturn(re)
  skip:;
  char *token;
  if(n)
  {
    cJSON_AddItemToObject(root, "login", cJSON_CreateTrue());
    cJSON_AddItemToObject(root, "admin", cJSON_CreateFalse());
    //TODO: HAndle DIED TOKENS
    if(auth_login(&token, l[0]->ID, email, mdps, 0) < 0)
    {
      free_membres(l, n);
      return handler_gen_ERR_AUTHTOKEN_GET_FAIL(root, status);
    }
    cJSON_AddItemToObject(root, "auth", cJSON_CreateString(token));
    
    cJSON* obj = cJSON_CreateObject();

    cJSON_AddItemToObject(obj, "idPers", cJSON_CreateNumber(l[0]->ID));
    cJSON_AddItemToObject(obj, "numEqp", cJSON_CreateNumber(l[0]->IDEq));
    cJSON_AddItemToObject(obj, "nomM", cJSON_CreateString(l[0]->NOM));
    cJSON_AddItemToObject(obj, "prenomM", cJSON_CreateString(l[0]->PRENOM));
    cJSON_AddItemToObject(obj, "grade", cJSON_CreateString(l[0]->GRADE));
    cJSON_AddItemToObject(obj, "emailM", cJSON_CreateString(l[0]->EMAIL));

    cJSON_AddItemToObject(root, "info", obj);
    free_membres(l,n);
  }
  else
  {
    re = db_pg_chck_admin(email, mdps);
    
    if(re == 1) {
      cJSON_AddItemToObject(root, "login", cJSON_CreateTrue());
      cJSON_AddItemToObject(root, "admin", cJSON_CreateTrue());
      if(auth_login(&token, -1, email, mdps, 1) < 0)
      {
        free(token);
        return handler_gen_ERR_AUTHTOKEN_GET_FAIL(root, status);
      }
      cJSON_AddItemToObject(root, "auth", cJSON_CreateString(token));
    } else {
      cJSON_AddItemToObject(root, "login", cJSON_CreateFalse());
    }
  }
  return root;
}

cJSON *FETCH_equipe(int *status, REQUEST *Rqst)
{
  cJSON *root = handler_generateValidationJSON();
  cJSON *arg;
  char *expected;

  int *numEqp = NULL, nNumEqp = -1, ChefEqp = -1;
  char* intitule = NULL, *acronym = NULL, *domaine = NULL;

  if(Rqst ->BODY != NULL) {
    $$CheckArrayExistance("numEqp")
    {
      cJSON *i;
      int u = 0;
      numEqp = calloc(cJSON_GetArraySize(arg), sizeof(int));
      cJSON_ArrayForEach(i, arg) 
      {
        if(!cJSON_IsNumber(i))
          continue;
        numEqp[u] = cJSON_GetNumberValue(i);
        u++;
      }
      nNumEqp = u;
    }  
    $$End 
    $$CheckNumberExistance("chefEqp")
      ChefEqp = cJSON_GetNumberValue(arg);
    $$End
    $$CheckStringExistance("intituleEqp")
      intitule = cJSON_GetStringValue(arg);
    $$End
    $$CheckStringExistance("acronyme")
      acronym = cJSON_GetStringValue(arg);
    $$End
    $$CheckStringExistance("domaine")
      domaine = cJSON_GetStringValue(arg);
    $$End
  }
  int nEQPS;
  EQUIPE **EQPS;

  int re = db_pg_get_equipes(&nEQPS, &EQPS, numEqp, nNumEqp, intitule, ChefEqp, acronym, domaine);
  if(!numEqp) free(numEqp);
  if(!intitule) free(intitule);
  if(!acronym) free(acronym);
  if(!domaine) free(domaine);
  CheckDBReturn(re)

  cJSON * arr = cJSON_CreateArray();
    for (int i = 0; i < nEQPS; i++) {
      if(re == -4 )
        break;
    cJSON* obj = cJSON_CreateObject();

    cJSON_AddItemToObject(obj, "numEqp", cJSON_CreateNumber(EQPS[i]->ID));
    cJSON_AddItemToObject(obj, "intituleEqp", cJSON_CreateString(EQPS[i]->INTITULE));
    cJSON_AddItemToObject(obj, "chefEqp", cJSON_CreateNumber(EQPS[i]->IDCHEF));
    cJSON_AddItemToObject(obj, "acronyme", cJSON_CreateString(EQPS[i]->ACRONYM));
    cJSON_AddItemToObject(obj, "domaine", cJSON_CreateString(EQPS[i]->DOMAINE));

    cJSON_AddItemToArray(arr, obj);
    }
  free_equipes(EQPS, nEQPS);
  cJSON_AddItemToObject(root, "equipes", arr);

  return root;
}

cJSON* FETCH_membre(int *status, REQUEST *Rqst)
{
  cJSON* root = handler_generateValidationJSON();
  cJSON* arg;
  char* expected;

  int id = -1, nids = 0, numEqp = -2 , valide = -1, supprime = -1;
  char *nomM = NULL, *prenomM = NULL, *grade= NULL, *emailM = NULL;

  if(Rqst-> BODY)
  {
    /// TODO: Make it an Array
    $$CheckNumberExistance("idM")
      id = cJSON_GetNumberValue(arg);
      nids ++;
    $$End
    $$CheckNumberExistance("numEqp")
      numEqp = cJSON_GetNumberValue(arg);
    $$End
    $$CheckBooleanExistance("valide")
      valide = cJSON_IsTrue(arg);
    $$End
    $$CheckBooleanExistance("supprime")
      supprime = cJSON_IsTrue(arg);
    $$End
    $$CheckStringExistance("nomM");
      nomM = cJSON_GetStringValue(arg);
    $$End
    $$CheckStringExistance("prenomM")
      prenomM = cJSON_GetStringValue(arg);
    $$End
    $$CheckStringExistance("grade")
      grade = cJSON_GetStringValue(arg);
    $$End
    $$CheckStringExistance("emailM")
      emailM = cJSON_GetStringValue(arg);
    $$End
  }

  int n;
  PERSONNE **list;
  int ids[] = { id };
  int re = db_pg_get_membre(&n, &list, ids, nids, valide, supprime, numEqp, nomM, prenomM, grade, emailM, NULL);
  if(!nomM) free(nomM);
  if(!prenomM) free(prenomM);
  if(!grade) free(grade);
  if(!emailM) free(emailM);
  if(re <= 0)
    free_membres(list, n);
  CheckDBReturn(re)

  cJSON* arr = cJSON_CreateArray();
  for(int i = 0 ; i < n ; i++)
  {
    if(re == -4)
      break;

    cJSON* obj = cJSON_CreateObject();

    cJSON_AddItemToObject(obj, "idPers", cJSON_CreateNumber(list[i]->ID));
    cJSON_AddItemToObject(obj, "numEqp", cJSON_CreateNumber(list[i]->IDEq));
    cJSON_AddItemToObject(obj, "nomM", cJSON_CreateString(list[i]->NOM));
    cJSON_AddItemToObject(obj, "prenomM", cJSON_CreateString(list[i]->PRENOM));
    cJSON_AddItemToObject(obj, "grade", cJSON_CreateString(list[i]->GRADE));
    cJSON_AddItemToObject(obj, "emailM", cJSON_CreateString(list[i]->EMAIL));

    cJSON_AddItemToArray(arr, obj);
  }
  free_membres(list, n);
  cJSON_AddItemToObject(root, "membres", arr);

  return root;
}


// TODO: Improuve memory leaks
cJSON *FETCH_publie(int *status, REQUEST *Rqst)
{
  cJSON* root = handler_generateValidationJSON();
  cJSON* arg;
  char* expected;

  PUBLIE ** f_publie = NULL; int nf_publie = 0;
  int ** f_publie_users = NULL,  *nf_publie_users = NULL; 
  PRODUCTION **f_prod = NULL; int nf_prod = 0;
    
  int supprimer = -1, nProds = 0, nidMs = 0, nIdents = 0;
  int64_t* idProds = NULL;
  int *idMs = NULL;
  char **ident = NULL, *typep = NULL;
  
  int64_t DateA = -1, DateB = -1;
  char *intitule = NULL, *edition = NULL, *lieu = NULL, *volume = NULL, *interval1 = NULL;
  char *interval2 = NULL, *numPage = NULL, *identifiant = NULL;
  char *titre1 = NULL, *titre2 = NULL, *type = NULL;
  int64_t Date1 = -1, Date2 = -1;
  int npages = 0;

  CHAPITRE **ltype_chap = NULL;
  int nltype_chap = 0;
  
  COMMUNICATION **ltype_com = NULL;
  int nltype_com = 0;

  PUBLICATION **ltype_pub = NULL;
  int nltype_pub = 0;

  OUVRAGE **ltype_ouv = NULL;
  int nltype_ouv = 0;

  if(Rqst->BODY)
  {
    $$CheckBooleanExistance("supprimer")
      supprimer = cJSON_IsTrue(arg);
    $$End
    $$CheckArrayExistance("idProds")
    {
      cJSON *i;
      int u = 0;
      idProds = calloc(cJSON_GetArraySize(arg), sizeof(int64_t));
      cJSON_ArrayForEach(i, arg) 
      {
        if(!cJSON_IsString(i))
          continue;
        idProds[u] = strtoll(cJSON_GetStringValue(i), NULL, 10);
        u++;
      }
      nProds = u;
    }  
    $$End
    $$CheckArrayExistance("idPers")
    {
      cJSON *i;
      int u = 0;
      idMs = calloc(cJSON_GetArraySize(arg), sizeof(int));
      cJSON_ArrayForEach(i, arg) 
      {
        if(!cJSON_IsNumber(i))
          continue;
        idMs[u] = cJSON_GetNumberValue(i);
        u++;
      }
      nidMs = u;
    }  
    $$End
    $$CheckArrayExistance("idents")
    {
      cJSON *i;
      int u = 0;
      ident = calloc(cJSON_GetArraySize(arg), sizeof(char *));
      cJSON_ArrayForEach(i, arg) 
      {
        if(!cJSON_IsString(i))
          continue;
        ident[u] = cJSON_GetStringValue(i);
        u++;
      }
      nIdents = u;
    }  
    $$End
    $$CheckStringExistance("DateA")
    {
      DateA = parse_time(cJSON_GetStringValue(arg));
      $$CheckStringExistance("DateB")
        DateB = parse_time(cJSON_GetStringValue(arg));
        if(DateB < DateA){
          return handler_gen_ERR_INVALID_ARG(root, status, "DateB", "DateB must be < DateA");
        }    
      $$End
    }
    $$End
    $$CheckStringExistance("typeProd")
      typep = cJSON_GetStringValue(arg);
      if(!strcmp(typep, "chapitre"))
      {
        $$CheckStringExistance("intituleChap")
        intitule = cJSON_GetStringValue(arg);
        $$End
        $$CheckStringExistance("editionChap")
        edition = cJSON_GetStringValue(arg);
        $$End
        $$CheckStringExistance("lieuPublicationChap")
        lieu = cJSON_GetStringValue(arg);
        $$End
        $$CheckStringExistance("volumeChap")
        volume = cJSON_GetStringValue(arg);
        $$End
        $$CheckStringExistance("datePublicationChap")
        Date1 = parse_time(cJSON_GetStringValue(arg));
        $$End
        $$CheckStringExistance("intervalPagesChap")
        interval1 = cJSON_GetStringValue(arg);
        $$End
      }
      else if(!strcmp(typep, "communication"))
      {
        $$CheckStringExistance("titreCom")
        titre1 = cJSON_GetStringValue(arg);
        $$End
        $$CheckStringExistance("titreManifestation")
        titre2 = cJSON_GetStringValue(arg);
        $$End
        $$CheckStringExistance("dateComDeb")
        Date1 = parse_time(cJSON_GetStringValue(arg));
        $$End
        $$CheckStringExistance("dateComFin")
        Date2 = parse_time(cJSON_GetStringValue(arg));
        $$End
        $$CheckStringExistance("lieu")
        lieu = cJSON_GetStringValue(arg);
        $$End
        $$CheckStringExistance("typeCom")
        typep = cJSON_GetStringValue(arg);
        $$End
      }
      else if(!strcmp(typep, "publication"))
      {
        $$CheckStringExistance("titrePub")
        titre1 = cJSON_GetStringValue(arg);
        $$End
        $$CheckStringExistance("titreJournal")
        titre2 = cJSON_GetStringValue(arg);
        $$End
        $$CheckStringExistance("volumePub")
        volume = cJSON_GetStringValue(arg);
        $$End
        $$CheckStringExistance("intervalPagesPub")
        interval1 = cJSON_GetStringValue(arg);
        $$End
        $$CheckStringExistance("numPage")
        numPage = cJSON_GetStringValue(arg);
        $$End
        $$CheckStringExistance("datePub")
        Date1 = parse_time(cJSON_GetStringValue(arg));
        $$End
        $$CheckStringExistance("typePub")
        typep = cJSON_GetStringValue(arg);
        $$End
      }
      else if(!strcmp(typep, "ouvrage"))
      {
        $$CheckStringExistance("intituleOuv")
        intitule = cJSON_GetStringValue(arg);
        $$End
        $$CheckStringExistance("editionOuv")
        edition = cJSON_GetStringValue(arg);
        $$End 
        $$CheckStringExistance("lieuOuv") 
        lieu = cJSON_GetStringValue(arg);
        $$End
        $$CheckStringExistance("volumeOuv")
        volume = cJSON_GetStringValue(arg);
        $$End
        $$CheckStringExistance("datePublicationOuv")
        Date1 = strtoll(cJSON_GetStringValue(arg), NULL, 10);
        $$End
        $$CheckNumberExistance("nbrPages")
        npages = cJSON_GetNumberValue(arg);
        $$End
      }
      else
      {
        return handler_gen_ERR_INVALID_ARG
        (
          root,
          status,
          "typep",
          "Type Production Must be either {chapitre, communication, publication, ouvrage} or not Mentioned to begin with."
        );
      }
    $$End 
  }

  int n = 0, re; 
  PUBLIE **lpublie;
  int nlpublie;
  
  re = db_pg_get_publie(
    &n, 
    &lpublie, 
    idMs, 
    nidMs, 
    idProds, 
    nProds, 
    DateA, 
    DateB
  );
  nlpublie = n;
  CheckDBReturn(re)
  re = 0;
  int64_t *publie_prods;
  int npublie;

  if(nProds >= 1)
  {
    if(n >= 1)
    {
      publie_prods = calloc(sizeof(int), n);
      for (int i = 0; i < nProds; i++) {
        for (int u = 0; u < n; u ++) {
          if(idProds[i] == lpublie[u]->IDProduction)
          {
            publie_prods[re] = idProds[i];
            re++;
            break;
          }
        }
      }
      npublie = re;
    }
    else
    {
      publie_prods = idProds;
      npublie = n;
    }
  }
  else if(n >= 1) {
    publie_prods = calloc(sizeof(int64_t), n);
    for (int i = 0; i < n; i++) {
      int found_duplicate = 0;
      for( int j = 0 ; j < re ; j++){
        if(publie_prods[j] == lpublie[i]->IDProduction)
        {
          found_duplicate = 1;
          break;
        }
      }
      if(found_duplicate)
        continue;
      publie_prods[re] = lpublie[i]->IDProduction;
      re++;
    }
    npublie = re;
  }
  if(!nlpublie)
    goto gen_arr;

  if(idMs != NULL)
  {
    re = db_pg_get_publie(
      &nlpublie, 
      &lpublie, 
      NULL, 
      -1, 
      publie_prods, 
      npublie, 
      -1,
      -1
    );
    CheckDBReturn(re)
  }

  PRODUCTION ** lprods = NULL;
  int nlprods = 0;
  n = 0;
  re = db_pg_get_production(
    &n, 
    &lprods, 
    supprimer, 
    publie_prods, 
    npublie, 
    (const char **) ident, 
    nIdents, 
    typep
  );
  CheckDBReturn(re)
  nlprods = n;
  if(lprods == NULL) 
    goto gen_arr;
  n = 0;
  PRODUCTION **ltype = NULL;
  int nltype = 0;
  if(typep != NULL)
  {
    if(!strcmp(typep, "chapitre"))
      re = db_pg_get_chapitre(
        &n, 
        (CHAPITRE ***)&ltype, 
        publie_prods, 
        npublie, 
        intitule, 
        edition, 
        lieu, 
        volume, 
        Date1, 
        Date2, 
        interval1
      );
    else if(!strcmp(typep, "communication"))
      re = db_pg_get_communication(
        &n, 
        (COMMUNICATION ***)&ltype, 
        publie_prods, 
        npublie, 
        titre1, 
        titre2, 
        Date1, 
        Date2,
        Date1 +1,
        Date2 +1,
        lieu, 
        type
      ); 
    else if(!strcmp(typep, "publication"))
      re = db_pg_get_publication(
        &n, 
        (PUBLICATION ***)&ltype, 
        publie_prods, 
        npublie, 
        titre1, 
        titre2, 
        volume, 
        numPage, 
        interval1, 
        Date1,
        Date2,
        type
      );
    else if(!strcmp(typep, "ouvrage"))
      re = db_pg_get_ouvrage(
        &n, 
        (OUVRAGE ***)&ltype, 
        publie_prods, 
        npublie, 
        intitule, 
        edition, 
        lieu, 
        volume, 
        Date1,
        Date2,
        npages
      );
    CheckDBReturn(re)
      nltype = n;
  }
  else
  {
    n = 0;
    ltype_chap = NULL;
    re = db_pg_get_chapitre(
        &n, 
        &ltype_chap, 
        publie_prods, 
        npublie, 
        intitule, 
        edition, 
        lieu, 
        volume, 
        Date1, 
        Date2, 
        interval1
      );
    CheckDBReturn(re)
    nltype += (nltype_chap = n);

    n= 0;
    ltype_com = NULL;
    re = db_pg_get_communication(
        &n, 
        &ltype_com, 
        publie_prods, 
        npublie, 
        titre1, 
        titre2, 
        Date1, 
        Date2, 
        Date1+1, 
        Date2+1, 
        lieu, 
        type
      );
    CheckDBReturn(re)
    nltype += (nltype_com = n);
    
    n =0;
    ltype_pub = NULL;
    re = db_pg_get_publication(
        &n, 
        &ltype_pub, 
        publie_prods, 
        npublie, 
        titre1, 
        titre2, 
        volume, 
        numPage, 
        interval1, 
        Date1, 
        Date2,
        type
      );
    CheckDBReturn(re)
    nltype += (nltype_pub = n);

    n=0;
    ltype_ouv = NULL;
    re = db_pg_get_ouvrage(
        &n, 
        (OUVRAGE ***)&ltype_ouv, 
        publie_prods, 
        npublie, 
        intitule, 
        edition, 
        lieu, 
        volume, 
        Date1,
        Date2,
        npages
      );
    CheckDBReturn(re)
    nltype += (nltype_ouv = n);

    ltype = calloc(sizeof(PRODUCTION *), nltype);
    n = 0;
    for(int i = 0; i < nltype_chap; i++) {
      ltype[n] = (PRODUCTION *)ltype_chap[i];
      n++;
    }
    free(ltype_chap);
    for (int i = 0 ; i < nltype_com; i++) {
      ltype[n] = (PRODUCTION *)ltype_com[i];
      n++; 
    }
    free(ltype_com);
    for (int i = 0; i < nltype_pub; i++) {
      ltype[n] = (PRODUCTION *)ltype_pub[i];
      n++;
    }
    free(ltype_pub);
    for(int i = 0; i < nltype_ouv; i++) {
      ltype[n] = (PRODUCTION *)ltype_ouv[i];
      n++;
    }
    free(ltype_ouv);
  }
  
  if(
    (typep != NULL && ltype == NULL ) 
    || publie_prods == NULL 
    ||( ( supprimer >= 0 || nIdents >= 1) && lprods == NULL)
  )
    goto gen_arr;

  if(ltype == NULL)
  {
    nf_prod = nlprods;
    f_prod = lprods;
    lprods = NULL;
  }
  else
  {
    nf_prod = 0;
    f_prod = calloc(sizeof(PRODUCTION *), nlprods);

    for (int i = 0; i < nlprods; i++) {
      for (int u = 0; u < nltype; u++) {
        if(lprods[i]->ID == ltype[u]->ID)
        {
          f_prod[nf_prod] = ltype[u];
          nf_prod++;
          free_production(lprods[i]);
          lprods[i]= NULL;
          break;
        }
      }
    }
  }

  if( nf_prod >= 1)
  {
    f_publie =        calloc(sizeof(PUBLIE *), nf_prod);
    f_publie_users =  calloc(sizeof(int*), nf_prod);
    nf_publie_users = calloc(sizeof(int), nf_prod);
    nf_publie = 0;
    
    for (int i = 0; i < nf_prod; i++) {
      for (int u = 0; u < nlpublie; u++) {
        if(f_prod [i]->ID == lpublie[u]->IDProduction)
        {
          int found_duplicate = 0;
          for( int j = 0 ; j < nf_publie ; j++){
            if(f_publie[j] ->IDProduction == lpublie[u]->IDProduction)
            {
              found_duplicate = 1;
              break;
            }
          }
          if(found_duplicate)
            continue;
          f_publie[nf_publie] = lpublie[u];
          int occ = 0;
          for(int j = 0; j < nlpublie ; j ++) {
            if(f_prod[i]->ID == lpublie[j]->IDProduction)
              occ++;
          }
          f_publie_users[nf_publie] = calloc(sizeof(int), occ);
          nf_publie_users[nf_publie] = 0;
          int y = 0;
          for(int j = 0; j < nlpublie ; j ++) {
            if(f_prod[i]->ID == lpublie[j]->IDProduction ) {
              f_publie_users[nf_publie][y] = lpublie[j]->IDPersonne;
              nf_publie_users[nf_publie]++;
              y++;
              if(u != j) lpublie[j] = NULL;
            }
          }
          nf_publie++;
        }
      }
    }
  }
  gen_arr:;

  // Free useless variables

  if(!idProds) free(idProds);
  if(!idMs) free(idMs);
  if(!intitule) free(intitule);
  if(!edition) free(edition);
  if(!lieu) free(lieu);
  if(!volume) free(volume);
  if(!interval1) free(interval1);
  if(!interval2) free(interval2);
  if(!numPage) free(numPage);
  if(!identifiant) free(identifiant);
  if(!titre1) free(titre1);
  if(!titre2) free(titre2);
  if(!type) free(type);
  for(int i = 0 ; i < nIdents ; i ++)
    free(ident[i]);
  if(nIdents) free(ident);

  cJSON * publ_arr = cJSON_CreateArray();

  for(int i = 0 ; i < nf_prod ; i++) {
    for(int u = 0 ; u < nf_publie ; u++) {
      for(int j = 0; j < nltype ; j++) {
        if(f_prod[i]->ID == f_publie[u]->IDProduction && f_prod[i]->ID == ltype[j]->ID)
        {
          cJSON *item = cJSON_CreateObject();
          char * tmp = NULL;
          tmp = ltoa(f_prod[i]->ID);
          cJSON_AddItemToObject(item, "idProd", cJSON_CreateString(tmp));
          cJSON *arr = cJSON_CreateArray();
          cJSON *extern_arr = cJSON_CreateArray();
          int y = 0;
          n = 0;
          PERSONNE ** nl = NULL;
          re = db_pg_get_membre(
              &n, 
              &nl, 
              f_publie_users[u], 
              nf_publie_users[u], 
              -2, 
              -1,
              -2, 
              NULL, 
              NULL, 
              NULL, 
              NULL, 
              NULL
            );
          CheckDBReturn(re)
          for(int x = 0; x < nf_publie_users[u] ; x++ ) {
            int insert = 0;
            for(int f = 0; f < n ; f++) {
              if(f_publie_users[u][x] == nl[f]->ID) {
                cJSON *t = cJSON_CreateArray();
                cJSON_AddItemToArray(t, cJSON_CreateNumber(nl[f]->ID));
                cJSON_AddItemToArray(t, cJSON_CreateString(nl[f]->NOM));
                cJSON_AddItemToArray(t, cJSON_CreateString(nl[f]->PRENOM));
                cJSON_AddItemToArray(arr, t);
                insert = 1;
                break;
              }
            }
            if(insert)
              continue;
          }
          n = 0;
          nl = NULL;
          re = db_pg_get_externe(&n, &nl, f_publie_users[u], nf_publie_users[u], NULL, NULL);
          // FIXME: CATASTROFIC if re >= 0 MEMORY LEAK!
          CheckDBReturn(re)
          for(int x = 0; x < nf_publie_users[u] ; x++ ) {
            int insert =0;
            for(int f = 0; f < n; f++) {
              if(f_publie_users[u][x] == nl[f]->ID) {
                cJSON *t = cJSON_CreateArray();
                cJSON_AddItemToArray(t, cJSON_CreateString(nl[f]->NOM));
                cJSON_AddItemToArray(t, cJSON_CreateString(nl[f]->PRENOM));
                cJSON_AddItemToArray(extern_arr, t);
                insert += 1;
                break;
              }
            }
            if(insert == 1)
              continue;
          }
          cJSON_AddItemToObject(item, "idMs", arr);
          cJSON_AddItemToObject(item, "externe", extern_arr);
          char *r = convert_time(f_publie[u]->Date);
          cJSON_AddItemToObject(item, "Date", cJSON_CreateString(r));
          free(r);
          cJSON_AddItemToObject(item, "supprimer", f_prod[i]->SUPPRIMER ? cJSON_CreateTrue() : cJSON_CreateFalse());
          cJSON_AddItemToObject(item, "ident", cJSON_CreateString(f_prod[i]->IDENTIFIANT));
          cJSON_AddItemToObject(item, "typeprod", cJSON_CreateString(f_prod[i]->TYPEPROD));
          if(!strcmp(f_prod[i]->TYPEPROD, "chapitre"))
          {
            cJSON_AddItemToObject(item, "intituleChap", cJSON_CreateString(((CHAPITRE *)ltype[j])->INTITULE));
            cJSON_AddItemToObject(item, "editionChap", cJSON_CreateString(((CHAPITRE *)ltype[j])->EDITION));
            cJSON_AddItemToObject(item, "lieuChap", cJSON_CreateString(((CHAPITRE *)ltype[j])->LIEU));
            cJSON_AddItemToObject(item, "volumeChap", cJSON_CreateString(((CHAPITRE *)ltype[j])->VOLUME));
            char *r = convert_time(((CHAPITRE *)ltype[j])->DATE);
            cJSON_AddItemToObject(item, "dateChap", cJSON_CreateString(r));
            free(r);
            cJSON_AddItemToObject(item, "intervalPagesChap", cJSON_CreateString(((CHAPITRE *)ltype[j])->INTERVAL));
          }
          else if(!strcmp(f_prod[i]->TYPEPROD, "communication"))
          {
            cJSON_AddItemToObject(item, "titreCom", cJSON_CreateString(((COMMUNICATION *)ltype[j])->TITRECOM));
            cJSON_AddItemToObject(item, "titreManifestation", cJSON_CreateString(((COMMUNICATION *)ltype[j])->TITREMAN));
            char *r = convert_time(((COMMUNICATION* )ltype[j])->DATEDEB);
            cJSON_AddItemToObject(item, "dateComDeb", cJSON_CreateString(r));
            free(r);
            r = convert_time(((COMMUNICATION* )ltype[j])->DATEFIN);
            cJSON_AddItemToObject(item, "dateComFin", cJSON_CreateString(r));
            free(r);
            cJSON_AddItemToObject(item, "lieuCom", cJSON_CreateString(((COMMUNICATION *)ltype[j])->LIEU));
            cJSON_AddItemToObject(item, "typeCom", cJSON_CreateString(((COMMUNICATION *)ltype[j])->TYPE));
          }
          else if(!strcmp(f_prod[i]->TYPEPROD, "publication"))
          {
            cJSON_AddItemToObject(item, "titrePub", cJSON_CreateString(((PUBLICATION *)ltype[j])->TITREPUB));
            cJSON_AddItemToObject(item, "titreJournal", cJSON_CreateString(((PUBLICATION *)ltype[j])->TITREJRNL));
            cJSON_AddItemToObject(item, "numPage", cJSON_CreateString(((PUBLICATION *)ltype[j])->NUMPAGE));
            cJSON_AddItemToObject(item, "volumePub", cJSON_CreateString(((PUBLICATION *)ltype[j])->VOLUME));
            cJSON_AddItemToObject(item, "intervalPagesPub", cJSON_CreateString(((PUBLICATION *)ltype[j])->INTERVALPAGES));
            char *r = convert_time(((PUBLICATION *)ltype[j])->DATE);
            cJSON_AddItemToObject(item, "datePub", cJSON_CreateString(r));
            free(r);
            cJSON_AddItemToObject(item, "typePub", cJSON_CreateString(((PUBLICATION *)ltype[j])->TYPE));
          }
          else if(!strcmp(f_prod[i]->TYPEPROD, "ouvrage"))
          {
            cJSON_AddItemToObject(item, "intituleOuv", cJSON_CreateString(((OUVRAGE *)ltype[j])->INTITULE));
            cJSON_AddItemToObject(item, "editionOuv", cJSON_CreateString(((OUVRAGE *)ltype[j])->EDITION));
            cJSON_AddItemToObject(item, "lieuOuv", cJSON_CreateString(((OUVRAGE *)ltype[j])->LIEU));
            cJSON_AddItemToObject(item, "volumeOuv", cJSON_CreateString(((OUVRAGE *)ltype[j])->VOLUME));
            char *r = convert_time(((OUVRAGE *)ltype[j])->DATE);
            cJSON_AddItemToObject(item, "dateOuv", cJSON_CreateString(r));
            free(r);
            cJSON_AddItemToObject(item, "npages", cJSON_CreateNumber(((OUVRAGE *)ltype[j])->NPAGES));
          }
          cJSON_AddItemToArray(publ_arr, item);
          break;
        }
        }
    }
  }


  // Free data

  cJSON_Delete(arg);

  if(nf_publie_users)
  {
    for(int i = 0; i < *nf_publie_users ; i++)
      free(f_publie_users[i]);
    free(f_publie_users);
  }

  free_publies(lpublie, nlpublie);
  if(!publie_prods) free(publie_prods);
  if(typep)
  {
    if(!strcmp(typep, "chapitre"))
      free_chapitres((CHAPITRE **)ltype, nltype);
    else if(!strcmp(typep, "communication"))
      free_communications((COMMUNICATION **)ltype, nltype);
    else if(!strcmp(typep, "publication"))
      free_publications((PUBLICATION **)ltype, nltype);
    else if(!strcmp(typep, "ouvrage"))
      free_ouvrages((OUVRAGE **)ltype, nltype);
  }
  else{
    n = 0;
    for(int i = 0; i < nltype_chap; i++) {
      free_chapitre((CHAPITRE *)ltype[n]);
      n++;
    }
    for (int i = 0 ; i < nltype_com; i++) {
      free_communication((COMMUNICATION *)ltype[n]);
      n++; 
    }
    for (int i = 0; i < nltype_pub; i++) {
      free_publication((PUBLICATION *)ltype[n]);
      n++;
    }
    for(int i = 0; i < nltype_ouv; i++) {
      free_ouvrage((OUVRAGE *)ltype[n]);
      n++;
    }
  }

  cJSON_AddItemToObject(root, "productions", publ_arr);

  return root;
}

cJSON *FETCH_generate_canvas(int *status, REQUEST *Rqst)
{
  cJSON *root = handler_generateValidationJSON();
  cJSON *arg;
  char *expected;

  CheckNumberExistance("year")
  int year = cJSON_GetNumberValue(arg);
  time_t t = time(NULL);

  gen_html_out(year, __PDF_TITLE, &t);
  char **r = gen_pdf_out(year, __PDF_TITLE, &t);

  cJSON_AddItemToObject(root, "Result", cJSON_CreateString(r[0]));
  if(!strcmp(r[0], "Generation Succeded"))
    cJSON_AddItemToObject(root, "Filename", cJSON_CreateString(strrchr(r[1], '/') +1));

  return root;
}
typedef struct time_cjson{
  cJSON*  json;
  int     index;
  time_t  time;
} tm_cj;

int comp_tm_cj(const void *a, const void *b)
{
  return ((tm_cj*)b)->time - ((tm_cj*)a)->time;
}

cJSON *FETCH_list_pdf(int *status, REQUEST *Rqst)
{
  cJSON *root = handler_generateValidationJSON();
  cJSON *arg;
  char *expected;

  tinydir_dir dir;
  tinydir_open(&dir, TMP_PATH);
  
  cJSON *arr = cJSON_CreateArray();
  int files;
  while (dir.has_next)
  {
  	tinydir_file file;
  	tinydir_readfile(&dir, &file);
    if(!strcmp(file.extension, "pdf"))
    {
      struct stat st;
      FILE *f = fopen(file.path, "r+");
      stat(file.path, &st);
      fclose(f);
      cJSON *obj = cJSON_CreateObject();

      cJSON_AddItemToObject(obj, "Name", cJSON_CreateString(file.name));
      cJSON_AddItemToObject(obj, "Size", cJSON_CreateNumber(st.st_size));
      char tmp[strlen(file.name)], tmpb[strlen(file.name)];
      char *tmp1, *tmp2 = NULL;
      tmp1 = strchr(file.name, '_');
      if(tmp1 != NULL && *tmp1 == '_')
      {
        tmp1 ++; 
        tmp2 = strchrnul(tmp1, '_');
        int len = tmp2 -tmp1;
        strncpy(tmp, tmp1, len);
        tmp[len] = '\0';
      }
      cJSON_AddItemToObject(obj, "Year", cJSON_CreateString(tmp));
      
      if(tmp2 != NULL && *tmp2 == '_')
      {
        tmp1 = tmp2 +1; 
        tmp2 = strchrnul(tmp1, '.');
        int len = tmp2 -tmp1;
        strncpy(tmpb, tmp1, len);
        tmpb[len] = '\0';
      }
      cJSON_AddItemToObject(
        obj, 
        "Gen Time", 
        cJSON_CreateString(
          tmp2 == NULL ?
            convert_time_extra(st.st_ctim.tv_sec)
          :
            tmpb
        )
      );
      cJSON_AddItemToArray(arr, obj);
    }
    tinydir_next(&dir);
  }
  int u = 0, x = cJSON_GetArraySize(arr);
  tm_cj tab[x];
  cJSON *dup, *arr2 = cJSON_CreateArray();
  cJSON_ArrayForEach(dup, arr)
  {
    tab[u].index = u;
    tab[u].json = cJSON_Duplicate(dup, cJSON_False);
    tab[u].time = cJSON_GetNumberValue(cJSON_GetObjectItem(dup, "Date_s"));
    u++;
  }
  
  cJSON_Delete(arr);
  qsort((void *)tab, x, sizeof(tm_cj), comp_tm_cj);

  for(int i = 0; i < x; i++)
  {
    cJSON_AddItemToArray(arr2, tab[i].json);
  }

  cJSON_AddItemToObject(root, "Files", arr2);

  tinydir_close(&dir);

  return root;
}

cJSON *FETCH_list_years(int *status, REQUEST *Rqst)
{
  cJSON *root = handler_generateValidationJSON();
  cJSON *arg;
  char *expected;
  int nl;
  int64_t *l;

  int re = db_pg_get_years(&nl, &l);
  cJSON* arr = cJSON_CreateArray();
  for(int i = 0; i < nl ; i++) {
    cJSON_AddItemToArray(arr, cJSON_CreateNumber(l[i]));
  }

  cJSON_AddItemToObject(root, "Years", arr);
  return root;
}