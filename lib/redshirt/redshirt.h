
/*

  RedShirt library

	Designed to encrypt and decrypt sensitive files,
	such as save games or data files

  */


#ifndef _included_redshirt_h
#define _included_redshirt_h

#include <stdio.h>

#include "tosser.h"

//#ifdef _DEBUG
//#include "slasher.h"
//#endif


// ============================================================
// Basic routines =============================================


void RsInitialise ( char *apppath );                                            // Creates a temp directory
void RsCleanUp ();																// Deletes all created files



// ============================================================
// Encryption routines ========================================



bool RsFileExists		( char *filename );
bool RsFileEncrypted	( char *filename );
bool RsFileEncryptedNoVerify ( char *filename );


bool RsEncryptFile		( char *filename );						// Overwrites origional with encrypted
bool RsDecryptFile		( char *filename );						// Overwrites origional with decrypted


FILE *RsFileOpen		( char *filename, char *mode = "rb" );		// preserves origional
void  RsFileClose		( char *filename, FILE *file );



// ============================================================
// Archive file routines ======================================


bool RsLoadArchive			( char *filename );

FILE *RsArchiveFileOpen		( char *filename, char *mode );		      // Looks for file apppath/filename					
char *RsArchiveFileOpen		( char *filename );					      // Opens from filename first, then from zip file
bool RsArchiveFileLoaded	( char *filename );

void RsArchiveFileClose		( char *filename, FILE *file = NULL );

// Extra folders searched for loose files before apppath and the archives
// (used for mods). Each must end in '/'. The most recently added is searched
// first, so add them in load order and the last one wins.
void RsAddSearchPath		( const char *path );

// Finds filename as a loose file (search paths, then apppath) without looking
// in the archives. Writes the full path to result and returns true if found.
bool RsFindLooseFile		( const char *filename, char *result, size_t resultsize );

void RsCloseArchive			( char *filename );									// Frees all memory (how nice)

DArray <char *> *RsListArchive ( char *path = NULL, char *filter = NULL );

#endif
