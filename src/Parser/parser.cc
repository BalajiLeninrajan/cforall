/* A Bison parser, made by GNU Bison 3.8.2.  */

/* Bison implementation for Yacc-like parsers in C

   Copyright (C) 1984, 1989-1990, 2000-2015, 2018-2021 Free Software Foundation,
   Inc.

   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.

   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.

   You should have received a copy of the GNU General Public License
   along with this program.  If not, see <https://www.gnu.org/licenses/>.  */

/* As a special exception, you may create a larger work that contains
   part or all of the Bison parser skeleton and distribute that work
   under terms of your choice, so long as that work isn't itself a
   parser generator using the skeleton or a modified version thereof
   as a parser skeleton.  Alternatively, if you modify or redistribute
   the parser skeleton itself, you may (at your option) remove this
   special exception, which will cause the skeleton and the resulting
   Bison output files to be licensed under the GNU General Public
   License without this special exception.

   This special exception was added by the Free Software Foundation in
   version 2.2 of Bison.  */

/* C LALR(1) parser skeleton written by Richard Stallman, by
   simplifying the original so-called "semantic" parser.  */

/* DO NOT RELY ON FEATURES THAT ARE NOT DOCUMENTED in the manual,
   especially those whose name start with YY_ or yy_.  They are
   private implementation details that can be changed or removed.  */

/* All symbols defined below should begin with yy or YY, to avoid
   infringing on user name space.  This should be done even for local
   variables, as they might otherwise be expanded by user macros.
   There are some unavoidable exceptions within include files to
   define necessary library symbols; they are noted "INFRINGES ON
   USER NAME SPACE" below.  */

/* Identify Bison output, and Bison version.  */
#define YYBISON 30802

/* Bison version string.  */
#define YYBISON_VERSION "3.8.2"

/* Skeleton name.  */
#define YYSKELETON_NAME "yacc.c"

/* Pure parsers.  */
#define YYPURE 0

/* Push parsers.  */
#define YYPUSH 0

/* Pull parsers.  */
#define YYPULL 1




/* First part of user prologue.  */
#line 34 "Parser/parser.yy"

#define YYDEBUG_LEXER_TEXT( yylval )					// lexer loads this up each time
#define YYDEBUG 1										// get the pretty debugging code to compile
#define YYERROR_VERBOSE									// more information in syntax errors

#undef __GNUC_MINOR__

#include <cstdio>
#include <sstream>
#include <stack>
#include <vector>
using namespace std;

#include "DeclarationNode.hpp"                          // for DeclarationNode, ...
#include "ExpressionNode.hpp"                           // for ExpressionNode, ...
#include "InitializerNode.hpp"                          // for InitializerNode, ...
#include "ParserTypes.hpp"
#include "StatementNode.hpp"                            // for build_...
#include "TypedefTable.hpp"
#include "TypeData.hpp"
#include "AST/Type.hpp"                                 // for BasicType, BasicKind
#include "Common/SemanticError.hpp"                     // error_str
#include "Common/Utility.hpp"                           // for maybeMoveBuild, maybeBuild, CodeLo...
#include "Common/Iterate.hpp"							// for reverseIterate
#include "AST/Attribute.hpp"							// for Attribute
#include "AST/Print.hpp"								// for print
#include "LSP/Lsp.hpp"									// for LSP::enabled, LSP::addDiagnostic

// lex uses __null in a boolean context, it's fine.
#ifdef __clang__
#pragma GCC diagnostic ignored "-Wparentheses-equality"
#endif

extern DeclarationNode * parseTree;
extern ast::Linkage::Spec linkage;
extern TypedefTable typedefTable;

stack<ast::Linkage::Spec> linkageStack;

bool appendStr( string & to, string & from ) {
	// 1. Multiple strings are concatenated into a single string but not combined internally. The reason is that
	//    "\x12" "3" is treated as 2 characters versus 1 because "escape sequences are converted into single members of
	//    the execution character set just prior to adjacent string literal concatenation" (C11, Section 6.4.5-8). It is
	//    easier to let the C compiler handle this case.
	//
	// 2. String encodings are transformed into canonical form (one encoding at start) so the encoding can be found
	//    without searching the string, e.g.: "abc" L"def" L"ghi" => L"abc" "def" "ghi". Multiple encodings must match,
	//    e.g., u"a" U"b" L"c" is disallowed.

	if ( from[0] != '"' ) {								// encoding ?
		if ( to[0] != '"' ) {							// encoding ?
			if ( to[0] != from[0] || to[1] != from[1] ) { // different encodings ?
				yyerror( "non-matching string encodings for string-literal concatenation" );
				return false;							// parse error, must call YYERROR in action
			} else if ( from[1] == '8' ) {
				from.erase( 0, 1 );						// remove 2nd encoding
			} // if
		} else {
			if ( from[1] == '8' ) {						// move encoding to start
				to = "u8" + to;
				from.erase( 0, 1 );						// remove 2nd encoding
			} else {
				to = from[0] + to;
			} // if
		} // if
		from.erase( 0, 1 );								// remove 2nd encoding
	} // if
	to += " " + from;									// concatenated into single string
	return true;
} // appendStr

// Source ranges for the LSP dump: nameLoc is the token naming a declaration or type, extent covers a whole
// declaration and bodyLoc the braces of an aggregate.

static DeclarationNode * setNameLoc( DeclarationNode * decl, const CodeLocation & loc ) {
	if ( decl ) decl->nameLoc = loc;
	return decl;
} // setNameLoc

static DeclarationNode * setExtent( DeclarationNode * decls, const CodeLocation & loc ) {
	for ( DeclarationNode * cur = decls ; cur ; cur = cur->next ) {
		if ( cur->extent.isUnset() ) cur->extent = loc;
	} // for
	return decls;
} // setExtent

static TypeData * setTypeNameLoc( TypeData * type, const CodeLocation & loc ) {
	if ( type ) type->nameLoc = loc;
	return type;
} // setTypeNameLoc

static DeclarationNode * setAggrLocs( DeclarationNode * decl, const CodeLocation & name, const CodeLocation & extent, const CodeLocation & body ) {
	if ( decl && decl->type ) {
		decl->type->nameLoc = name;
		decl->type->extent = extent;
		decl->type->bodyLoc = body;
	} // if
	return decl;
} // setAggrLocs

static CodeLocation span( const CodeLocation & first, const CodeLocation & last ) {
	CodeLocation loc = first;
	loc.last_line = last.last_line;
	loc.last_column = last.last_column;
	loc.last_pline = last.last_pline;
	return loc;
} // span

DeclarationNode * distTypeSpec( DeclarationNode * typeSpec, DeclarationNode * declList ) {
	// Distribute type specifier across all declared variables, e.g., static, const, __attribute__.
	assert( declList );

	// Do not distribute attributes for aggregates because the attributes surrounding the aggregate belong it not the
	// variables in the declaration list, e.g.,
	//
	//   struct __attribute__(( aligned(128) )) S { ...
	//   } v1 __attribute__(( aligned(64) )), v2 __attribute__(( aligned(32) )), v3;
	//   struct S v4;
	//
	// v1 => 64, v2 =>32, v3 => 128, v2 => 128
	//
	// Anonymous aggregates are a special case because there is no aggregate to bind the attribute to; hence it floats
	// to the declaration list.
	//
	//   struct __attribute__(( aligned(128) )) /*anonymous */ { ... } v1;
	//
	// v1 => 128

	bool copyattr = ! (typeSpec->type && typeSpec->type->kind == TypeData::Aggregate && ! typeSpec->type->aggregate.anon );

	// addType copies the type information for the aggregate instances from typeSpec into cl's aggInst.aggregate.
	DeclarationNode * cl = (new DeclarationNode)->addType( typeSpec ); // typeSpec IS DELETED!!!

	// Start at second variable in declaration list and clone the type specifiers for each variable.
	for ( DeclarationNode * cur = declList->next ; cur != nullptr; cur = cur->next ) {
		cl->cloneBaseType( cur, copyattr );				// cur is modified
	} // for

	// Add first variable in declaration list with hidden type information in aggInst.aggregate, which is used by
	// extractType to recover the type for the aggregate instances.
	declList->addType( cl, copyattr );					// cl IS DELETED!!!
	return declList;
} // distTypeSpec

void distAttr( DeclarationNode * attributes, DeclarationNode * declaration ) {
	// distribute attributes across all declaring list
	for ( DeclarationNode * attr = attributes; attr != nullptr ; attr = attr->next ) {
		for ( DeclarationNode * decl = declaration ; decl != nullptr ; decl = decl->next ) {
			decl->attributes.insert( decl->attributes.begin(), attr->attributes.begin(), attr->attributes.end() );
		} // for
	} // for
} // distAttr

void distExt( DeclarationNode * declaration ) {
	// distribute EXTENSION across all declarations
	for ( DeclarationNode * decl = declaration ; decl != nullptr ; decl = decl->next ) {
		decl->set_extension( true );
	} // for
} // distExt

void distInl( DeclarationNode * declaration ) {
	// distribute INLINE across all declarations
	for ( DeclarationNode * decl = declaration ; decl != nullptr ; decl = decl->next ) {
		decl->set_inLine( true );
	} // for
} // distInl

void distQual( DeclarationNode * declaration, DeclarationNode * qualifiers ) {
	// distribute qualifiers across all non-variable declarations in a distribution statemement
	for ( DeclarationNode * decl = declaration ; decl != nullptr ; decl = decl->next ) {
		// SKULLDUGGERY: Distributions are parsed inside out, so qualifiers are added to declarations inside out. Since
		// addQualifiers appends to the back of the list, the forall clauses are in the wrong order (right to left). To
		// get the qualifiers in the correct order and still use addQualifiers (otherwise, 90% of addQualifiers has to
		// be copied to add to front), the appropriate forall pointers are interchanged before calling addQualifiers.
		DeclarationNode * clone = qualifiers->clone();
		if ( qualifiers->type ) {						// forall clause ? (handles SC)
			if ( decl->type->kind == TypeData::Aggregate ) { // struct/union ?
				swap( clone->type->forall, decl->type->aggregate.params );
				decl->addQualifiers( clone );
			} else if ( decl->type->kind == TypeData::AggregateInst && decl->type->aggInst.aggregate->aggregate.body ) { // struct/union ?
				// Create temporary node to hold aggregate, call addQualifiers as above, then put nodes back together.
				DeclarationNode newnode;
				swap( newnode.type, decl->type->aggInst.aggregate );
				swap( clone->type->forall, newnode.type->aggregate.params );
				newnode.addQualifiers( clone );
				swap( newnode.type, decl->type->aggInst.aggregate );
			} else if ( decl->type->kind == TypeData::Function ) { // routines ?
				swap( clone->type->forall, decl->type->forall );
				decl->addQualifiers( clone );
			} // if
		} else {										// just SC qualifiers
			decl->addQualifiers( clone );
		} // if
	} // for
	delete qualifiers;
} // distQual

// There is an ambiguity for inline generic-routine return-types and generic routines.
//   forall( otype T ) struct S { int i; } bar( T ) {}
// Does the forall bind to the struct or the routine, and how would it be possible to explicitly specify the binding.
//   forall( otype T ) struct S { int T; } forall( otype W ) bar( W ) {}
// Currently, the forall is associated with the routine, and the generic type has to be separately defined:
//   forall( otype T ) struct S { int T; };
//   forall( otype W ) bar( W ) {}

void rebindForall( DeclarationNode * declSpec, DeclarationNode * funcDecl ) {
	if ( declSpec->type->kind == TypeData::Aggregate ) { // ignore aggregate definition
		funcDecl->type->forall = declSpec->type->aggregate.params; // move forall from aggregate to function type
		declSpec->type->aggregate.params = nullptr;
	} // if
} // rebindForall

string * build_postfix_name( string * name ) {
	*name = string("__postfix_func_") + *name;
	return name;
} // build_postfix_name

DeclarationNode * fieldDecl( DeclarationNode * typeSpec, DeclarationNode * fieldList ) {
	if ( fieldList == nullptr ) {
		if ( !( typeSpec->type && typeSpec->type->kind == TypeData::Aggregate ) ) { // int; no fieldList
			// printf( "fieldDecl1 typeSpec %p\n", typeSpec ); typeSpec->type->print( std::cout );
			SemanticWarning( yylloc, Warning::SuperfluousDecl );
			return nullptr;
		} // if
		// printf( "fieldDecl2 typeSpec %p\n", typeSpec ); typeSpec->type->print( std::cout );
		fieldList = DeclarationNode::newName( nullptr ); // struct S { ... } no fieldList
	} // if

	// printf( "fieldDecl3 typeSpec %p\n", typeSpec ); typeSpec->print( std::cout, 0 );
	DeclarationNode * temp = distTypeSpec( typeSpec, fieldList ); // mark all fields in list
	// printf( "fieldDecl4 temp %p\n", temp ); temp->print( std::cout, 0 );
	return temp;
} // fieldDecl

#define NEW_ZERO new ExpressionNode( build_constantInteger( yylloc, *new string( "0" ) ) )
#define NEW_ONE  new ExpressionNode( build_constantInteger( yylloc, *new string( "1" ) ) )
#define UPDOWN( compop, left, right ) (compop == OperKinds::LThan || compop == OperKinds::LEThan || compop == OperKinds::Neq ? left : right)
#define MISSING_ANON_FIELD "illegal syntax, missing loop fields with an anonymous loop index is meaningless as loop index is unavailable in loop body."
#define MISSING_LOW "illegal syntax, missing low value for ascanding range so index is uninitialized."
#define MISSING_HIGH "illegal syntax, missing high value for descending range so index is uninitialized."

static ForCtrl * makeForCtrl( const CodeLocation & location, DeclarationNode * init, OperKinds compop, ExpressionNode * comp, ExpressionNode * inc ) {
	// Wrap both comp/inc if they are non-null.
	if ( comp ) comp = new ExpressionNode( build_binary_val( location,
		compop,
		new ExpressionNode( build_varref( location, new string( *init->name ) ) ),
		comp ) );
	if ( inc ) inc = new ExpressionNode( build_binary_val( location,
		// choose += or -= for upto/downto
		UPDOWN( compop, OperKinds::PlusAssn, OperKinds::MinusAssn ),
		new ExpressionNode( build_varref( location, new string( *init->name ) ) ),
		inc ) );
	// The StatementNode call frees init->name, it must happen later.
	return new ForCtrl( new StatementNode( init ), comp, inc );
}

ForCtrl * forCtrl( const CodeLocation & location, DeclarationNode * index, ExpressionNode * start, OperKinds compop, ExpressionNode * comp, ExpressionNode * inc ) {
	if ( index->initializer ) {
		SemanticError( location, "illegal syntax, direct initialization disallowed. Use instead: type var; initialization ~ comparison ~ increment." );
	} // if
	if ( index->next ) {
		SemanticError( location, "illegal syntax, multiple loop indexes disallowed in for-loop declaration." );
	} // if
	DeclarationNode * initDecl = index->addInitializer( new InitializerNode( start ) );
	return makeForCtrl( location, initDecl, compop, comp, inc );
} // forCtrl

ForCtrl * forCtrl( const CodeLocation & location, ExpressionNode * type, string * index, ExpressionNode * start, OperKinds compop, ExpressionNode * comp, ExpressionNode * inc, const CodeLocation & indexLoc = CodeLocation() ) {
	ast::ConstantExpr * constant = dynamic_cast<ast::ConstantExpr *>(type->expr.get());
	if ( constant && (constant->rep == "0" || constant->rep == "1") ) {
		type = new ExpressionNode( new ast::CastExpr( location, maybeMoveBuild(type), new ast::BasicType( ast::BasicKind::SignedInt ) ) );
	} // if
	DeclarationNode * initDecl = distTypeSpec(
		DeclarationNode::newTypeof( type, true ),
		setNameLoc( DeclarationNode::newName( index ), indexLoc )->addInitializer( new InitializerNode( start ) )
	);
	return makeForCtrl( location, initDecl, compop, comp, inc );
} // forCtrl

#define MISSING_LOOP_INDEX "illegal syntax, only a single identifier or declaration allowed in initialization, e.g., for ( i; ... ) or for ( int i; ... ). Expression disallowed."

ForCtrl * forCtrl( const CodeLocation & location, ExpressionNode * type, ExpressionNode * index, ExpressionNode * start, OperKinds compop, ExpressionNode * comp, ExpressionNode * inc ) {
	if ( auto identifier = dynamic_cast<ast::NameExpr *>(index->expr.get()) ) {
		return forCtrl( location, type, new string( identifier->name ), start, compop, comp, inc, identifier->location );
	} else {
		SemanticError( location, MISSING_LOOP_INDEX ); return nullptr;
	} // if
} // forCtrl

ForCtrl * enumRangeCtrl( ExpressionNode * index_expr, OperKinds compop, ExpressionNode * range_over_expr, DeclarationNode * type ) {
	assert( compop == OperKinds::LEThan || compop == OperKinds::GEThan );
	if ( auto identifier = dynamic_cast<ast::NameExpr *>(index_expr->expr.get()) ) {
		DeclarationNode * indexDecl =
			setNameLoc( DeclarationNode::newName( new std::string(identifier->name) ), identifier->location )->addType( type );
		return new ForCtrl( new StatementNode( indexDecl ), range_over_expr, compop );
	} else {
		SemanticError( yylloc, MISSING_LOOP_INDEX ); return nullptr;
	} // if
} // enumRangeCtrl

// An error reported by the action of an invalid-syntax rule. In LSP mode it is recorded, and the action then uses
// YYERROR (or, in an error production, carries on) so the parser recovers as from any syntax error. Otherwise it
// ends translation.
static void syntaxError( const CodeLocation & location, const string & msg ) {
	if ( LSP::enabled ) {
		SemanticErrorThrow = true;
		LSP::addDiagnostic( location, "error", msg );
		return;
	} // if
	SemanticError( location, msg );
} // syntaxError

static void IdentifierBeforeIdentifier( string & identifier1, string & identifier2, const char * kind ) {
	syntaxError( yylloc, "illegal syntax, adjacent identifiers \"" + identifier1 + "\" and \"" + identifier2
				 + "\" are not meaningful in an " + kind + ".\n"
				 "Possible cause is misspelled type name or missing generic parameter." );
} // IdentifierBeforeIdentifier

static void IdentifierBeforeType( string & identifier, const char * kind ) {
	syntaxError( yylloc, "illegal syntax, identifier \"" + identifier + "\" cannot appear before a " + kind + ".\n"
				 "Possible cause is misspelled storage/CV qualifier, misspelled typename, or missing generic parameter." );
} // IdentifierBeforeType

bool forall = false;									// aggregate have one or more forall qualifiers ?

// Syntax error recovery, in LSP mode only: the error productions in statement_decl, statement_list_nodecl and
// external_definition let the parser carry on after a syntax error, so the rest of the file is still translated.
// Otherwise they end the parse at the first error, as before they existed. The code the parser skips may have
// opened typedef scopes without closing them. Blocks, switch bodies and external
// definitions record the scope depth at their start, and recovery goes back to the innermost one.
static vector<size_t> recoveryDepths;

static void enterRecoveryScope() {
	typedefTable.enterScope();
	recoveryDepths.push_back( typedefTable.depth() );
} // enterRecoveryScope

static void leaveRecoveryScope() {
	if ( ! recoveryDepths.empty() ) recoveryDepths.pop_back();
	typedefTable.leaveScope();
} // leaveRecoveryScope

static void recoverFromSyntaxError() {
	if ( ! recoveryDepths.empty() ) typedefTable.restoreDepth( recoveryDepths.back() );
	forall = false;
} // recoverFromSyntaxError

// Top-level definitions go into parseTree as soon as they are parsed, so the ones before a syntax error the parser
// cannot recover from are kept.
static DeclarationNode * parseTreeLast = nullptr;

static void addToParseTree( DeclarationNode * decls ) {
	if ( ! decls ) return;
	if ( parseTree ) {
		( parseTreeLast ? parseTreeLast : parseTree )->set_last( decls );
	} else {
		parseTree = decls;
	} // if
	parseTreeLast = decls->get_last();
} // addToParseTree

// https://www.gnu.org/software/bison/manual/bison.html#Location-Type
// Empty symbols (e.g., push, attribute_list_opt) sit at the end of the previous token, so they are skipped at both
// ends of a rule; otherwise a rule starting with one would begin at the previous token, possibly on an earlier line.
static inline bool emptyLoc( const CodeLocation & loc ) {
	return loc.first_line == loc.last_line && loc.first_column == loc.last_column;
}

#define YYLLOC_DEFAULT(Cur, Rhs, N)												\
if ( N ) {																		\
	int first_ = 1, last_ = N;													\
	while ( first_ < last_ && emptyLoc( YYRHSLOC( Rhs, first_ ) ) ) first_ += 1; \
	while ( last_ > first_ && emptyLoc( YYRHSLOC( Rhs, last_ ) ) ) last_ -= 1;	\
	(Cur).first_line   = YYRHSLOC( Rhs, first_ ).first_line;					\
	(Cur).first_column = YYRHSLOC( Rhs, first_ ).first_column;					\
	(Cur).last_line    = YYRHSLOC( Rhs, last_ ).last_line;						\
	(Cur).last_column  = YYRHSLOC( Rhs, last_ ).last_column;					\
	(Cur).filename     = YYRHSLOC( Rhs, first_ ).filename;						\
	(Cur).first_pline  = YYRHSLOC( Rhs, first_ ).first_pline;					\
	(Cur).last_pline   = YYRHSLOC( Rhs, last_ ).last_pline;						\
} else {																		\
	(Cur).first_line   = (Cur).last_line = YYRHSLOC( Rhs, 0 ).last_line;		\
	(Cur).first_column = (Cur).last_column = YYRHSLOC( Rhs, 0 ).last_column;	\
	(Cur).filename     = YYRHSLOC( Rhs, 0 ).filename;							\
	(Cur).first_pline  = (Cur).last_pline = YYRHSLOC( Rhs, 0 ).last_pline;		\
}

#line 459 "Parser/parser.cc"

# ifndef YY_CAST
#  ifdef __cplusplus
#   define YY_CAST(Type, Val) static_cast<Type> (Val)
#   define YY_REINTERPRET_CAST(Type, Val) reinterpret_cast<Type> (Val)
#  else
#   define YY_CAST(Type, Val) ((Type) (Val))
#   define YY_REINTERPRET_CAST(Type, Val) ((Type) (Val))
#  endif
# endif
# ifndef YY_NULLPTR
#  if defined __cplusplus
#   if 201103L <= __cplusplus
#    define YY_NULLPTR nullptr
#   else
#    define YY_NULLPTR 0
#   endif
#  else
#   define YY_NULLPTR ((void*)0)
#  endif
# endif

/* Use api.header.include to #include this header
   instead of duplicating it here.  */
#ifndef YY_YY_PARSER_PARSER_HH_INCLUDED
# define YY_YY_PARSER_PARSER_HH_INCLUDED
/* Debug traces.  */
#ifndef YYDEBUG
# define YYDEBUG 1
#endif
#if YYDEBUG
extern int yydebug;
#endif

/* Token kinds.  */
#ifndef YYTOKENTYPE
# define YYTOKENTYPE
  enum yytokentype
  {
    YYEMPTY = -2,
    YYEOF = 0,                     /* "end of file"  */
    YYerror = 256,                 /* error  */
    YYUNDEF = 257,                 /* "invalid token"  */
    TYPEDEF = 258,                 /* TYPEDEF  */
    EXTERN = 259,                  /* EXTERN  */
    STATIC = 260,                  /* STATIC  */
    AUTO = 261,                    /* AUTO  */
    REGISTER = 262,                /* REGISTER  */
    THREADLOCALGCC = 263,          /* THREADLOCALGCC  */
    THREADLOCALC11 = 264,          /* THREADLOCALC11  */
    INLINE = 265,                  /* INLINE  */
    FORTRAN = 266,                 /* FORTRAN  */
    NORETURN = 267,                /* NORETURN  */
    CONST = 268,                   /* CONST  */
    VOLATILE = 269,                /* VOLATILE  */
    RESTRICT = 270,                /* RESTRICT  */
    ATOMIC = 271,                  /* ATOMIC  */
    FORALL = 272,                  /* FORALL  */
    MUTEX = 273,                   /* MUTEX  */
    VIRTUAL = 274,                 /* VIRTUAL  */
    VTABLE = 275,                  /* VTABLE  */
    COERCE = 276,                  /* COERCE  */
    VOID = 277,                    /* VOID  */
    CHAR = 278,                    /* CHAR  */
    SHORT = 279,                   /* SHORT  */
    INT = 280,                     /* INT  */
    LONG = 281,                    /* LONG  */
    FLOAT = 282,                   /* FLOAT  */
    DOUBLE = 283,                  /* DOUBLE  */
    SIGNED = 284,                  /* SIGNED  */
    UNSIGNED = 285,                /* UNSIGNED  */
    BOOL = 286,                    /* BOOL  */
    COMPLEX = 287,                 /* COMPLEX  */
    IMAGINARY = 288,               /* IMAGINARY  */
    INT128 = 289,                  /* INT128  */
    UINT128 = 290,                 /* UINT128  */
    FLOAT80 = 291,                 /* FLOAT80  */
    uuFLOAT128 = 292,              /* uuFLOAT128  */
    FLOAT16 = 293,                 /* FLOAT16  */
    FLOAT32 = 294,                 /* FLOAT32  */
    FLOAT32X = 295,                /* FLOAT32X  */
    FLOAT64 = 296,                 /* FLOAT64  */
    FLOAT64X = 297,                /* FLOAT64X  */
    FLOAT128 = 298,                /* FLOAT128  */
    FLOAT128X = 299,               /* FLOAT128X  */
    FLOAT32X4 = 300,               /* FLOAT32X4  */
    FLOAT64X2 = 301,               /* FLOAT64X2  */
    SVFLOAT32 = 302,               /* SVFLOAT32  */
    SVFLOAT64 = 303,               /* SVFLOAT64  */
    SVBOOL = 304,                  /* SVBOOL  */
    DECIMAL32 = 305,               /* DECIMAL32  */
    DECIMAL64 = 306,               /* DECIMAL64  */
    DECIMAL128 = 307,              /* DECIMAL128  */
    ZERO_T = 308,                  /* ZERO_T  */
    ONE_T = 309,                   /* ONE_T  */
    SIZEOF = 310,                  /* SIZEOF  */
    TYPEOF = 311,                  /* TYPEOF  */
    VA_LIST = 312,                 /* VA_LIST  */
    VA_ARG = 313,                  /* VA_ARG  */
    AUTO_TYPE = 314,               /* AUTO_TYPE  */
    COUNTOF = 315,                 /* COUNTOF  */
    OFFSETOF = 316,                /* OFFSETOF  */
    BASETYPEOF = 317,              /* BASETYPEOF  */
    TYPEID = 318,                  /* TYPEID  */
    ENUM = 319,                    /* ENUM  */
    STRUCT = 320,                  /* STRUCT  */
    UNION = 321,                   /* UNION  */
    EXCEPTION = 322,               /* EXCEPTION  */
    GENERATOR = 323,               /* GENERATOR  */
    COROUTINE = 324,               /* COROUTINE  */
    MONITOR = 325,                 /* MONITOR  */
    THREAD = 326,                  /* THREAD  */
    OTYPE = 327,                   /* OTYPE  */
    FTYPE = 328,                   /* FTYPE  */
    DTYPE = 329,                   /* DTYPE  */
    TTYPE = 330,                   /* TTYPE  */
    TRAIT = 331,                   /* TRAIT  */
    LABEL = 332,                   /* LABEL  */
    SUSPEND = 333,                 /* SUSPEND  */
    ATTRIBUTE = 334,               /* ATTRIBUTE  */
    EXTENSION = 335,               /* EXTENSION  */
    IF = 336,                      /* IF  */
    ELSE = 337,                    /* ELSE  */
    SWITCH = 338,                  /* SWITCH  */
    CASE = 339,                    /* CASE  */
    DEFAULT = 340,                 /* DEFAULT  */
    DO = 341,                      /* DO  */
    WHILE = 342,                   /* WHILE  */
    FOR = 343,                     /* FOR  */
    BREAK = 344,                   /* BREAK  */
    CONTINUE = 345,                /* CONTINUE  */
    GOTO = 346,                    /* GOTO  */
    RETURN = 347,                  /* RETURN  */
    ELIF = 348,                    /* ELIF  */
    CHOOSE = 349,                  /* CHOOSE  */
    FALLTHROUGH = 350,             /* FALLTHROUGH  */
    WITH = 351,                    /* WITH  */
    WHEN = 352,                    /* WHEN  */
    WAITFOR = 353,                 /* WAITFOR  */
    WAITUNTIL = 354,               /* WAITUNTIL  */
    CORUN = 355,                   /* CORUN  */
    COFOR = 356,                   /* COFOR  */
    DISABLE = 357,                 /* DISABLE  */
    ENABLE = 358,                  /* ENABLE  */
    TRY = 359,                     /* TRY  */
    THROW = 360,                   /* THROW  */
    THROWRESUME = 361,             /* THROWRESUME  */
    AT = 362,                      /* AT  */
    ASM = 363,                     /* ASM  */
    ALIGNAS = 364,                 /* ALIGNAS  */
    ALIGNOF = 365,                 /* ALIGNOF  */
    __ALIGNOF = 366,               /* __ALIGNOF  */
    GENERIC = 367,                 /* GENERIC  */
    STATICASSERT = 368,            /* STATICASSERT  */
    IDENTIFIER = 369,              /* IDENTIFIER  */
    TYPEDIMname = 370,             /* TYPEDIMname  */
    TYPEDEFname = 371,             /* TYPEDEFname  */
    TYPEGENname = 372,             /* TYPEGENname  */
    TIMEOUT = 373,                 /* TIMEOUT  */
    WAND = 374,                    /* WAND  */
    WOR = 375,                     /* WOR  */
    CATCH = 376,                   /* CATCH  */
    RECOVER = 377,                 /* RECOVER  */
    CATCHRESUME = 378,             /* CATCHRESUME  */
    FIXUP = 379,                   /* FIXUP  */
    FINALLY = 380,                 /* FINALLY  */
    INTEGERconstant = 381,         /* INTEGERconstant  */
    CHARACTERconstant = 382,       /* CHARACTERconstant  */
    STRINGliteral = 383,           /* STRINGliteral  */
    DIRECTIVE = 384,               /* DIRECTIVE  */
    C23_ATTRIBUTE = 385,           /* C23_ATTRIBUTE  */
    FLOATING_DECIMALconstant = 386, /* FLOATING_DECIMALconstant  */
    FLOATING_FRACTIONconstant = 387, /* FLOATING_FRACTIONconstant  */
    FLOATINGconstant = 388,        /* FLOATINGconstant  */
    ARROW = 389,                   /* ARROW  */
    ICR = 390,                     /* ICR  */
    DECR = 391,                    /* DECR  */
    LS = 392,                      /* LS  */
    RS = 393,                      /* RS  */
    LE = 394,                      /* LE  */
    GE = 395,                      /* GE  */
    EQ = 396,                      /* EQ  */
    NE = 397,                      /* NE  */
    ANDAND = 398,                  /* ANDAND  */
    OROR = 399,                    /* OROR  */
    ATTR = 400,                    /* ATTR  */
    ELLIPSIS = 401,                /* ELLIPSIS  */
    EXPassign = 402,               /* EXPassign  */
    MULTassign = 403,              /* MULTassign  */
    DIVassign = 404,               /* DIVassign  */
    MODassign = 405,               /* MODassign  */
    PLUSassign = 406,              /* PLUSassign  */
    MINUSassign = 407,             /* MINUSassign  */
    LSassign = 408,                /* LSassign  */
    RSassign = 409,                /* RSassign  */
    ANDassign = 410,               /* ANDassign  */
    ERassign = 411,                /* ERassign  */
    ORassign = 412,                /* ORassign  */
    ErangeUpLt = 413,              /* ErangeUpLt  */
    ErangeUpLe = 414,              /* ErangeUpLe  */
    ErangeEq = 415,                /* ErangeEq  */
    ErangeNe = 416,                /* ErangeNe  */
    ErangeDownGt = 417,            /* ErangeDownGt  */
    ErangeDownGe = 418,            /* ErangeDownGe  */
    ErangeDownEq = 419,            /* ErangeDownEq  */
    ErangeDownNe = 420,            /* ErangeDownNe  */
    ATassign = 421,                /* ATassign  */
    THEN = 422                     /* THEN  */
  };
  typedef enum yytokentype yytoken_kind_t;
#endif
/* Token kinds.  */
#define YYEMPTY -2
#define YYEOF 0
#define YYerror 256
#define YYUNDEF 257
#define TYPEDEF 258
#define EXTERN 259
#define STATIC 260
#define AUTO 261
#define REGISTER 262
#define THREADLOCALGCC 263
#define THREADLOCALC11 264
#define INLINE 265
#define FORTRAN 266
#define NORETURN 267
#define CONST 268
#define VOLATILE 269
#define RESTRICT 270
#define ATOMIC 271
#define FORALL 272
#define MUTEX 273
#define VIRTUAL 274
#define VTABLE 275
#define COERCE 276
#define VOID 277
#define CHAR 278
#define SHORT 279
#define INT 280
#define LONG 281
#define FLOAT 282
#define DOUBLE 283
#define SIGNED 284
#define UNSIGNED 285
#define BOOL 286
#define COMPLEX 287
#define IMAGINARY 288
#define INT128 289
#define UINT128 290
#define FLOAT80 291
#define uuFLOAT128 292
#define FLOAT16 293
#define FLOAT32 294
#define FLOAT32X 295
#define FLOAT64 296
#define FLOAT64X 297
#define FLOAT128 298
#define FLOAT128X 299
#define FLOAT32X4 300
#define FLOAT64X2 301
#define SVFLOAT32 302
#define SVFLOAT64 303
#define SVBOOL 304
#define DECIMAL32 305
#define DECIMAL64 306
#define DECIMAL128 307
#define ZERO_T 308
#define ONE_T 309
#define SIZEOF 310
#define TYPEOF 311
#define VA_LIST 312
#define VA_ARG 313
#define AUTO_TYPE 314
#define COUNTOF 315
#define OFFSETOF 316
#define BASETYPEOF 317
#define TYPEID 318
#define ENUM 319
#define STRUCT 320
#define UNION 321
#define EXCEPTION 322
#define GENERATOR 323
#define COROUTINE 324
#define MONITOR 325
#define THREAD 326
#define OTYPE 327
#define FTYPE 328
#define DTYPE 329
#define TTYPE 330
#define TRAIT 331
#define LABEL 332
#define SUSPEND 333
#define ATTRIBUTE 334
#define EXTENSION 335
#define IF 336
#define ELSE 337
#define SWITCH 338
#define CASE 339
#define DEFAULT 340
#define DO 341
#define WHILE 342
#define FOR 343
#define BREAK 344
#define CONTINUE 345
#define GOTO 346
#define RETURN 347
#define ELIF 348
#define CHOOSE 349
#define FALLTHROUGH 350
#define WITH 351
#define WHEN 352
#define WAITFOR 353
#define WAITUNTIL 354
#define CORUN 355
#define COFOR 356
#define DISABLE 357
#define ENABLE 358
#define TRY 359
#define THROW 360
#define THROWRESUME 361
#define AT 362
#define ASM 363
#define ALIGNAS 364
#define ALIGNOF 365
#define __ALIGNOF 366
#define GENERIC 367
#define STATICASSERT 368
#define IDENTIFIER 369
#define TYPEDIMname 370
#define TYPEDEFname 371
#define TYPEGENname 372
#define TIMEOUT 373
#define WAND 374
#define WOR 375
#define CATCH 376
#define RECOVER 377
#define CATCHRESUME 378
#define FIXUP 379
#define FINALLY 380
#define INTEGERconstant 381
#define CHARACTERconstant 382
#define STRINGliteral 383
#define DIRECTIVE 384
#define C23_ATTRIBUTE 385
#define FLOATING_DECIMALconstant 386
#define FLOATING_FRACTIONconstant 387
#define FLOATINGconstant 388
#define ARROW 389
#define ICR 390
#define DECR 391
#define LS 392
#define RS 393
#define LE 394
#define GE 395
#define EQ 396
#define NE 397
#define ANDAND 398
#define OROR 399
#define ATTR 400
#define ELLIPSIS 401
#define EXPassign 402
#define MULTassign 403
#define DIVassign 404
#define MODassign 405
#define PLUSassign 406
#define MINUSassign 407
#define LSassign 408
#define RSassign 409
#define ANDassign 410
#define ERassign 411
#define ORassign 412
#define ErangeUpLt 413
#define ErangeUpLe 414
#define ErangeEq 415
#define ErangeNe 416
#define ErangeDownGt 417
#define ErangeDownGe 418
#define ErangeDownEq 419
#define ErangeDownNe 420
#define ATassign 421
#define THEN 422

/* Value type.  */
#if ! defined YYSTYPE && ! defined YYSTYPE_IS_DECLARED
union YYSTYPE
{
#line 426 "Parser/parser.yy"

	// A raw token can be used.
	Token tok;

	// The general node types hold some generic node or list of nodes.
	DeclarationNode * decl;
	InitializerNode * init;
	ExpressionNode * expr;
	StatementNode * stmt;
	ClauseNode * clause;
	TypeData * type;

	// Special "nodes" containing compound information.
	CondCtrl * ifctrl;
	ForCtrl * forctrl;
	LabelNode * labels;

	// Various flags and single values that become fields later.
	ast::AggregateDecl::Aggregate aggKey;
	ast::TypeDecl::Kind tclass;
	OperKinds oper;
	bool is_volatile;
	EnumHiding enum_hiding;
	ast::ExceptionKind except_kind;
	// String passes ownership with it.
	std::string * str;

	// Narrower node types are used to avoid constant unwrapping.
	ast::WaitForStmt * wfs;
	ast::WaitUntilStmt::ClauseNode * wucn;
	ast::GenericExpr * genexpr;

#line 879 "Parser/parser.cc"

};
typedef union YYSTYPE YYSTYPE;
# define YYSTYPE_IS_TRIVIAL 1
# define YYSTYPE_IS_DECLARED 1
#endif

/* Location type.  */
#if ! defined YYLTYPE && ! defined YYLTYPE_IS_DECLARED
typedef struct YYLTYPE YYLTYPE;
struct YYLTYPE
{
  int first_line;
  int first_column;
  int last_line;
  int last_column;
};
# define YYLTYPE_IS_DECLARED 1
# define YYLTYPE_IS_TRIVIAL 1
#endif


extern YYSTYPE yylval;
extern YYLTYPE yylloc;

int yyparse (void);


#endif /* !YY_YY_PARSER_PARSER_HH_INCLUDED  */
/* Symbol kind.  */
enum yysymbol_kind_t
{
  YYSYMBOL_YYEMPTY = -2,
  YYSYMBOL_YYEOF = 0,                      /* "end of file"  */
  YYSYMBOL_YYerror = 1,                    /* error  */
  YYSYMBOL_YYUNDEF = 2,                    /* "invalid token"  */
  YYSYMBOL_TYPEDEF = 3,                    /* TYPEDEF  */
  YYSYMBOL_EXTERN = 4,                     /* EXTERN  */
  YYSYMBOL_STATIC = 5,                     /* STATIC  */
  YYSYMBOL_AUTO = 6,                       /* AUTO  */
  YYSYMBOL_REGISTER = 7,                   /* REGISTER  */
  YYSYMBOL_THREADLOCALGCC = 8,             /* THREADLOCALGCC  */
  YYSYMBOL_THREADLOCALC11 = 9,             /* THREADLOCALC11  */
  YYSYMBOL_INLINE = 10,                    /* INLINE  */
  YYSYMBOL_FORTRAN = 11,                   /* FORTRAN  */
  YYSYMBOL_NORETURN = 12,                  /* NORETURN  */
  YYSYMBOL_CONST = 13,                     /* CONST  */
  YYSYMBOL_VOLATILE = 14,                  /* VOLATILE  */
  YYSYMBOL_RESTRICT = 15,                  /* RESTRICT  */
  YYSYMBOL_ATOMIC = 16,                    /* ATOMIC  */
  YYSYMBOL_FORALL = 17,                    /* FORALL  */
  YYSYMBOL_MUTEX = 18,                     /* MUTEX  */
  YYSYMBOL_VIRTUAL = 19,                   /* VIRTUAL  */
  YYSYMBOL_VTABLE = 20,                    /* VTABLE  */
  YYSYMBOL_COERCE = 21,                    /* COERCE  */
  YYSYMBOL_VOID = 22,                      /* VOID  */
  YYSYMBOL_CHAR = 23,                      /* CHAR  */
  YYSYMBOL_SHORT = 24,                     /* SHORT  */
  YYSYMBOL_INT = 25,                       /* INT  */
  YYSYMBOL_LONG = 26,                      /* LONG  */
  YYSYMBOL_FLOAT = 27,                     /* FLOAT  */
  YYSYMBOL_DOUBLE = 28,                    /* DOUBLE  */
  YYSYMBOL_SIGNED = 29,                    /* SIGNED  */
  YYSYMBOL_UNSIGNED = 30,                  /* UNSIGNED  */
  YYSYMBOL_BOOL = 31,                      /* BOOL  */
  YYSYMBOL_COMPLEX = 32,                   /* COMPLEX  */
  YYSYMBOL_IMAGINARY = 33,                 /* IMAGINARY  */
  YYSYMBOL_INT128 = 34,                    /* INT128  */
  YYSYMBOL_UINT128 = 35,                   /* UINT128  */
  YYSYMBOL_FLOAT80 = 36,                   /* FLOAT80  */
  YYSYMBOL_uuFLOAT128 = 37,                /* uuFLOAT128  */
  YYSYMBOL_FLOAT16 = 38,                   /* FLOAT16  */
  YYSYMBOL_FLOAT32 = 39,                   /* FLOAT32  */
  YYSYMBOL_FLOAT32X = 40,                  /* FLOAT32X  */
  YYSYMBOL_FLOAT64 = 41,                   /* FLOAT64  */
  YYSYMBOL_FLOAT64X = 42,                  /* FLOAT64X  */
  YYSYMBOL_FLOAT128 = 43,                  /* FLOAT128  */
  YYSYMBOL_FLOAT128X = 44,                 /* FLOAT128X  */
  YYSYMBOL_FLOAT32X4 = 45,                 /* FLOAT32X4  */
  YYSYMBOL_FLOAT64X2 = 46,                 /* FLOAT64X2  */
  YYSYMBOL_SVFLOAT32 = 47,                 /* SVFLOAT32  */
  YYSYMBOL_SVFLOAT64 = 48,                 /* SVFLOAT64  */
  YYSYMBOL_SVBOOL = 49,                    /* SVBOOL  */
  YYSYMBOL_DECIMAL32 = 50,                 /* DECIMAL32  */
  YYSYMBOL_DECIMAL64 = 51,                 /* DECIMAL64  */
  YYSYMBOL_DECIMAL128 = 52,                /* DECIMAL128  */
  YYSYMBOL_ZERO_T = 53,                    /* ZERO_T  */
  YYSYMBOL_ONE_T = 54,                     /* ONE_T  */
  YYSYMBOL_SIZEOF = 55,                    /* SIZEOF  */
  YYSYMBOL_TYPEOF = 56,                    /* TYPEOF  */
  YYSYMBOL_VA_LIST = 57,                   /* VA_LIST  */
  YYSYMBOL_VA_ARG = 58,                    /* VA_ARG  */
  YYSYMBOL_AUTO_TYPE = 59,                 /* AUTO_TYPE  */
  YYSYMBOL_COUNTOF = 60,                   /* COUNTOF  */
  YYSYMBOL_OFFSETOF = 61,                  /* OFFSETOF  */
  YYSYMBOL_BASETYPEOF = 62,                /* BASETYPEOF  */
  YYSYMBOL_TYPEID = 63,                    /* TYPEID  */
  YYSYMBOL_ENUM = 64,                      /* ENUM  */
  YYSYMBOL_STRUCT = 65,                    /* STRUCT  */
  YYSYMBOL_UNION = 66,                     /* UNION  */
  YYSYMBOL_EXCEPTION = 67,                 /* EXCEPTION  */
  YYSYMBOL_GENERATOR = 68,                 /* GENERATOR  */
  YYSYMBOL_COROUTINE = 69,                 /* COROUTINE  */
  YYSYMBOL_MONITOR = 70,                   /* MONITOR  */
  YYSYMBOL_THREAD = 71,                    /* THREAD  */
  YYSYMBOL_OTYPE = 72,                     /* OTYPE  */
  YYSYMBOL_FTYPE = 73,                     /* FTYPE  */
  YYSYMBOL_DTYPE = 74,                     /* DTYPE  */
  YYSYMBOL_TTYPE = 75,                     /* TTYPE  */
  YYSYMBOL_TRAIT = 76,                     /* TRAIT  */
  YYSYMBOL_LABEL = 77,                     /* LABEL  */
  YYSYMBOL_SUSPEND = 78,                   /* SUSPEND  */
  YYSYMBOL_ATTRIBUTE = 79,                 /* ATTRIBUTE  */
  YYSYMBOL_EXTENSION = 80,                 /* EXTENSION  */
  YYSYMBOL_IF = 81,                        /* IF  */
  YYSYMBOL_ELSE = 82,                      /* ELSE  */
  YYSYMBOL_SWITCH = 83,                    /* SWITCH  */
  YYSYMBOL_CASE = 84,                      /* CASE  */
  YYSYMBOL_DEFAULT = 85,                   /* DEFAULT  */
  YYSYMBOL_DO = 86,                        /* DO  */
  YYSYMBOL_WHILE = 87,                     /* WHILE  */
  YYSYMBOL_FOR = 88,                       /* FOR  */
  YYSYMBOL_BREAK = 89,                     /* BREAK  */
  YYSYMBOL_CONTINUE = 90,                  /* CONTINUE  */
  YYSYMBOL_GOTO = 91,                      /* GOTO  */
  YYSYMBOL_RETURN = 92,                    /* RETURN  */
  YYSYMBOL_ELIF = 93,                      /* ELIF  */
  YYSYMBOL_CHOOSE = 94,                    /* CHOOSE  */
  YYSYMBOL_FALLTHROUGH = 95,               /* FALLTHROUGH  */
  YYSYMBOL_WITH = 96,                      /* WITH  */
  YYSYMBOL_WHEN = 97,                      /* WHEN  */
  YYSYMBOL_WAITFOR = 98,                   /* WAITFOR  */
  YYSYMBOL_WAITUNTIL = 99,                 /* WAITUNTIL  */
  YYSYMBOL_CORUN = 100,                    /* CORUN  */
  YYSYMBOL_COFOR = 101,                    /* COFOR  */
  YYSYMBOL_DISABLE = 102,                  /* DISABLE  */
  YYSYMBOL_ENABLE = 103,                   /* ENABLE  */
  YYSYMBOL_TRY = 104,                      /* TRY  */
  YYSYMBOL_THROW = 105,                    /* THROW  */
  YYSYMBOL_THROWRESUME = 106,              /* THROWRESUME  */
  YYSYMBOL_AT = 107,                       /* AT  */
  YYSYMBOL_ASM = 108,                      /* ASM  */
  YYSYMBOL_ALIGNAS = 109,                  /* ALIGNAS  */
  YYSYMBOL_ALIGNOF = 110,                  /* ALIGNOF  */
  YYSYMBOL___ALIGNOF = 111,                /* __ALIGNOF  */
  YYSYMBOL_GENERIC = 112,                  /* GENERIC  */
  YYSYMBOL_STATICASSERT = 113,             /* STATICASSERT  */
  YYSYMBOL_IDENTIFIER = 114,               /* IDENTIFIER  */
  YYSYMBOL_TYPEDIMname = 115,              /* TYPEDIMname  */
  YYSYMBOL_TYPEDEFname = 116,              /* TYPEDEFname  */
  YYSYMBOL_TYPEGENname = 117,              /* TYPEGENname  */
  YYSYMBOL_TIMEOUT = 118,                  /* TIMEOUT  */
  YYSYMBOL_WAND = 119,                     /* WAND  */
  YYSYMBOL_WOR = 120,                      /* WOR  */
  YYSYMBOL_CATCH = 121,                    /* CATCH  */
  YYSYMBOL_RECOVER = 122,                  /* RECOVER  */
  YYSYMBOL_CATCHRESUME = 123,              /* CATCHRESUME  */
  YYSYMBOL_FIXUP = 124,                    /* FIXUP  */
  YYSYMBOL_FINALLY = 125,                  /* FINALLY  */
  YYSYMBOL_INTEGERconstant = 126,          /* INTEGERconstant  */
  YYSYMBOL_CHARACTERconstant = 127,        /* CHARACTERconstant  */
  YYSYMBOL_STRINGliteral = 128,            /* STRINGliteral  */
  YYSYMBOL_DIRECTIVE = 129,                /* DIRECTIVE  */
  YYSYMBOL_C23_ATTRIBUTE = 130,            /* C23_ATTRIBUTE  */
  YYSYMBOL_FLOATING_DECIMALconstant = 131, /* FLOATING_DECIMALconstant  */
  YYSYMBOL_FLOATING_FRACTIONconstant = 132, /* FLOATING_FRACTIONconstant  */
  YYSYMBOL_FLOATINGconstant = 133,         /* FLOATINGconstant  */
  YYSYMBOL_ARROW = 134,                    /* ARROW  */
  YYSYMBOL_ICR = 135,                      /* ICR  */
  YYSYMBOL_DECR = 136,                     /* DECR  */
  YYSYMBOL_LS = 137,                       /* LS  */
  YYSYMBOL_RS = 138,                       /* RS  */
  YYSYMBOL_LE = 139,                       /* LE  */
  YYSYMBOL_GE = 140,                       /* GE  */
  YYSYMBOL_EQ = 141,                       /* EQ  */
  YYSYMBOL_NE = 142,                       /* NE  */
  YYSYMBOL_ANDAND = 143,                   /* ANDAND  */
  YYSYMBOL_OROR = 144,                     /* OROR  */
  YYSYMBOL_ATTR = 145,                     /* ATTR  */
  YYSYMBOL_ELLIPSIS = 146,                 /* ELLIPSIS  */
  YYSYMBOL_EXPassign = 147,                /* EXPassign  */
  YYSYMBOL_MULTassign = 148,               /* MULTassign  */
  YYSYMBOL_DIVassign = 149,                /* DIVassign  */
  YYSYMBOL_MODassign = 150,                /* MODassign  */
  YYSYMBOL_PLUSassign = 151,               /* PLUSassign  */
  YYSYMBOL_MINUSassign = 152,              /* MINUSassign  */
  YYSYMBOL_LSassign = 153,                 /* LSassign  */
  YYSYMBOL_RSassign = 154,                 /* RSassign  */
  YYSYMBOL_ANDassign = 155,                /* ANDassign  */
  YYSYMBOL_ERassign = 156,                 /* ERassign  */
  YYSYMBOL_ORassign = 157,                 /* ORassign  */
  YYSYMBOL_ErangeUpLt = 158,               /* ErangeUpLt  */
  YYSYMBOL_ErangeUpLe = 159,               /* ErangeUpLe  */
  YYSYMBOL_ErangeEq = 160,                 /* ErangeEq  */
  YYSYMBOL_ErangeNe = 161,                 /* ErangeNe  */
  YYSYMBOL_ErangeDownGt = 162,             /* ErangeDownGt  */
  YYSYMBOL_ErangeDownGe = 163,             /* ErangeDownGe  */
  YYSYMBOL_ErangeDownEq = 164,             /* ErangeDownEq  */
  YYSYMBOL_ErangeDownNe = 165,             /* ErangeDownNe  */
  YYSYMBOL_ATassign = 166,                 /* ATassign  */
  YYSYMBOL_THEN = 167,                     /* THEN  */
  YYSYMBOL_168_ = 168,                     /* '}'  */
  YYSYMBOL_169_ = 169,                     /* '('  */
  YYSYMBOL_170_ = 170,                     /* '@'  */
  YYSYMBOL_171_ = 171,                     /* ')'  */
  YYSYMBOL_172_ = 172,                     /* '.'  */
  YYSYMBOL_173_ = 173,                     /* '['  */
  YYSYMBOL_174_ = 174,                     /* ']'  */
  YYSYMBOL_175_ = 175,                     /* ','  */
  YYSYMBOL_176_ = 176,                     /* ':'  */
  YYSYMBOL_177_ = 177,                     /* '{'  */
  YYSYMBOL_178_ = 178,                     /* '`'  */
  YYSYMBOL_179_ = 179,                     /* '^'  */
  YYSYMBOL_180_ = 180,                     /* '&'  */
  YYSYMBOL_181_ = 181,                     /* '*'  */
  YYSYMBOL_182_ = 182,                     /* '+'  */
  YYSYMBOL_183_ = 183,                     /* '-'  */
  YYSYMBOL_184_ = 184,                     /* '!'  */
  YYSYMBOL_185_ = 185,                     /* '~'  */
  YYSYMBOL_186_ = 186,                     /* '\\'  */
  YYSYMBOL_187_ = 187,                     /* '/'  */
  YYSYMBOL_188_ = 188,                     /* '%'  */
  YYSYMBOL_189_ = 189,                     /* '<'  */
  YYSYMBOL_190_ = 190,                     /* '>'  */
  YYSYMBOL_191_ = 191,                     /* '|'  */
  YYSYMBOL_192_ = 192,                     /* '?'  */
  YYSYMBOL_193_ = 193,                     /* '='  */
  YYSYMBOL_194_ = 194,                     /* ';'  */
  YYSYMBOL_YYACCEPT = 195,                 /* $accept  */
  YYSYMBOL_push = 196,                     /* push  */
  YYSYMBOL_recovery_push = 197,            /* recovery_push  */
  YYSYMBOL_recovery_pop = 198,             /* recovery_pop  */
  YYSYMBOL_pop = 199,                      /* pop  */
  YYSYMBOL_constant = 200,                 /* constant  */
  YYSYMBOL_quasi_keyword = 201,            /* quasi_keyword  */
  YYSYMBOL_identifier = 202,               /* identifier  */
  YYSYMBOL_identifier_at = 203,            /* identifier_at  */
  YYSYMBOL_identifier_or_type_name = 204,  /* identifier_or_type_name  */
  YYSYMBOL_string_literal = 205,           /* string_literal  */
  YYSYMBOL_string_literal_list = 206,      /* string_literal_list  */
  YYSYMBOL_primary_expression = 207,       /* primary_expression  */
  YYSYMBOL_generic_assoc_list = 208,       /* generic_assoc_list  */
  YYSYMBOL_generic_association = 209,      /* generic_association  */
  YYSYMBOL_postfix_expression = 210,       /* postfix_expression  */
  YYSYMBOL_field_name_list = 211,          /* field_name_list  */
  YYSYMBOL_field = 212,                    /* field  */
  YYSYMBOL_field_name = 213,               /* field_name  */
  YYSYMBOL_fraction_constants_opt = 214,   /* fraction_constants_opt  */
  YYSYMBOL_unary_expression = 215,         /* unary_expression  */
  YYSYMBOL_alignof_operator = 216,         /* alignof_operator  */
  YYSYMBOL_ptrref_operator = 217,          /* ptrref_operator  */
  YYSYMBOL_unary_operator = 218,           /* unary_operator  */
  YYSYMBOL_cast_expression = 219,          /* cast_expression  */
  YYSYMBOL_qualifier_cast_list = 220,      /* qualifier_cast_list  */
  YYSYMBOL_cast_modifier = 221,            /* cast_modifier  */
  YYSYMBOL_exponential_expression = 222,   /* exponential_expression  */
  YYSYMBOL_multiplicative_expression = 223, /* multiplicative_expression  */
  YYSYMBOL_additive_expression = 224,      /* additive_expression  */
  YYSYMBOL_shift_expression = 225,         /* shift_expression  */
  YYSYMBOL_relational_expression = 226,    /* relational_expression  */
  YYSYMBOL_equality_expression = 227,      /* equality_expression  */
  YYSYMBOL_AND_expression = 228,           /* AND_expression  */
  YYSYMBOL_exclusive_OR_expression = 229,  /* exclusive_OR_expression  */
  YYSYMBOL_inclusive_OR_expression = 230,  /* inclusive_OR_expression  */
  YYSYMBOL_logical_AND_expression = 231,   /* logical_AND_expression  */
  YYSYMBOL_logical_OR_expression = 232,    /* logical_OR_expression  */
  YYSYMBOL_conditional_expression = 233,   /* conditional_expression  */
  YYSYMBOL_constant_expression = 234,      /* constant_expression  */
  YYSYMBOL_argument_expression_list_opt = 235, /* argument_expression_list_opt  */
  YYSYMBOL_argument_expression_list = 236, /* argument_expression_list  */
  YYSYMBOL_argument_expression = 237,      /* argument_expression  */
  YYSYMBOL_assignment_expression = 238,    /* assignment_expression  */
  YYSYMBOL_assignment_expression_opt = 239, /* assignment_expression_opt  */
  YYSYMBOL_assignment_operator = 240,      /* assignment_operator  */
  YYSYMBOL_simple_assignment_operator = 241, /* simple_assignment_operator  */
  YYSYMBOL_compound_assignment_operator = 242, /* compound_assignment_operator  */
  YYSYMBOL_tuple = 243,                    /* tuple  */
  YYSYMBOL_tuple_expression_list = 244,    /* tuple_expression_list  */
  YYSYMBOL_comma_expression = 245,         /* comma_expression  */
  YYSYMBOL_comma_expression_opt = 246,     /* comma_expression_opt  */
  YYSYMBOL_statement = 247,                /* statement  */
  YYSYMBOL_labelled_statement = 248,       /* labelled_statement  */
  YYSYMBOL_compound_statement = 249,       /* compound_statement  */
  YYSYMBOL_statement_decl_list = 250,      /* statement_decl_list  */
  YYSYMBOL_statement_decl = 251,           /* statement_decl  */
  YYSYMBOL_statement_list_nodecl = 252,    /* statement_list_nodecl  */
  YYSYMBOL_expression_statement = 253,     /* expression_statement  */
  YYSYMBOL_selection_statement = 254,      /* selection_statement  */
  YYSYMBOL_elif_clause = 255,              /* elif_clause  */
  YYSYMBOL_conditional_declaration = 256,  /* conditional_declaration  */
  YYSYMBOL_case_value = 257,               /* case_value  */
  YYSYMBOL_case_value_list = 258,          /* case_value_list  */
  YYSYMBOL_case_label = 259,               /* case_label  */
  YYSYMBOL_case_label_list = 260,          /* case_label_list  */
  YYSYMBOL_case_clause = 261,              /* case_clause  */
  YYSYMBOL_switch_clause_list_opt = 262,   /* switch_clause_list_opt  */
  YYSYMBOL_switch_clause_list = 263,       /* switch_clause_list  */
  YYSYMBOL_iteration_statement = 264,      /* iteration_statement  */
  YYSYMBOL_for_control_expression_list = 265, /* for_control_expression_list  */
  YYSYMBOL_for_control_expression = 266,   /* for_control_expression  */
  YYSYMBOL_enum_key = 267,                 /* enum_key  */
  YYSYMBOL_updown = 268,                   /* updown  */
  YYSYMBOL_updownS = 269,                  /* updownS  */
  YYSYMBOL_updownEq = 270,                 /* updownEq  */
  YYSYMBOL_jump_statement = 271,           /* jump_statement  */
  YYSYMBOL_with_statement = 272,           /* with_statement  */
  YYSYMBOL_mutex_statement = 273,          /* mutex_statement  */
  YYSYMBOL_when_clause = 274,              /* when_clause  */
  YYSYMBOL_when_clause_opt = 275,          /* when_clause_opt  */
  YYSYMBOL_cast_expression_list = 276,     /* cast_expression_list  */
  YYSYMBOL_timeout = 277,                  /* timeout  */
  YYSYMBOL_wor = 278,                      /* wor  */
  YYSYMBOL_waitfor = 279,                  /* waitfor  */
  YYSYMBOL_wor_waitfor_clause = 280,       /* wor_waitfor_clause  */
  YYSYMBOL_waitfor_statement = 281,        /* waitfor_statement  */
  YYSYMBOL_wand = 282,                     /* wand  */
  YYSYMBOL_waituntil = 283,                /* waituntil  */
  YYSYMBOL_waituntil_clause = 284,         /* waituntil_clause  */
  YYSYMBOL_wand_waituntil_clause = 285,    /* wand_waituntil_clause  */
  YYSYMBOL_wor_waituntil_clause = 286,     /* wor_waituntil_clause  */
  YYSYMBOL_waituntil_statement = 287,      /* waituntil_statement  */
  YYSYMBOL_corun_statement = 288,          /* corun_statement  */
  YYSYMBOL_cofor_statement = 289,          /* cofor_statement  */
  YYSYMBOL_exception_statement = 290,      /* exception_statement  */
  YYSYMBOL_handler_clause = 291,           /* handler_clause  */
  YYSYMBOL_handler_predicate_opt = 292,    /* handler_predicate_opt  */
  YYSYMBOL_handler_key = 293,              /* handler_key  */
  YYSYMBOL_finally_clause = 294,           /* finally_clause  */
  YYSYMBOL_exception_declaration = 295,    /* exception_declaration  */
  YYSYMBOL_enable_disable_statement = 296, /* enable_disable_statement  */
  YYSYMBOL_enable_disable_key = 297,       /* enable_disable_key  */
  YYSYMBOL_asm_statement = 298,            /* asm_statement  */
  YYSYMBOL_asm_volatile_opt = 299,         /* asm_volatile_opt  */
  YYSYMBOL_asm_operands_opt = 300,         /* asm_operands_opt  */
  YYSYMBOL_asm_operands_list = 301,        /* asm_operands_list  */
  YYSYMBOL_asm_operand = 302,              /* asm_operand  */
  YYSYMBOL_asm_clobbers_list_opt = 303,    /* asm_clobbers_list_opt  */
  YYSYMBOL_asm_label_list = 304,           /* asm_label_list  */
  YYSYMBOL_declaration_list_opt = 305,     /* declaration_list_opt  */
  YYSYMBOL_declaration_list = 306,         /* declaration_list  */
  YYSYMBOL_KR_parameter_list_opt = 307,    /* KR_parameter_list_opt  */
  YYSYMBOL_KR_parameter_list = 308,        /* KR_parameter_list  */
  YYSYMBOL_local_label_declaration_opt = 309, /* local_label_declaration_opt  */
  YYSYMBOL_local_label_declaration_list = 310, /* local_label_declaration_list  */
  YYSYMBOL_local_label_list = 311,         /* local_label_list  */
  YYSYMBOL_declaration = 312,              /* declaration  */
  YYSYMBOL_static_assert = 313,            /* static_assert  */
  YYSYMBOL_cfa_declaration = 314,          /* cfa_declaration  */
  YYSYMBOL_cfa_variable_declaration = 315, /* cfa_variable_declaration  */
  YYSYMBOL_cfa_variable_specifier = 316,   /* cfa_variable_specifier  */
  YYSYMBOL_cfa_function_declaration = 317, /* cfa_function_declaration  */
  YYSYMBOL_cfa_function_specifier = 318,   /* cfa_function_specifier  */
  YYSYMBOL_cfa_function_return = 319,      /* cfa_function_return  */
  YYSYMBOL_cfa_typedef_declaration = 320,  /* cfa_typedef_declaration  */
  YYSYMBOL_typedef_declaration = 321,      /* typedef_declaration  */
  YYSYMBOL_typedef_expression = 322,       /* typedef_expression  */
  YYSYMBOL_c_declaration = 323,            /* c_declaration  */
  YYSYMBOL_declaring_list = 324,           /* declaring_list  */
  YYSYMBOL_general_function_declarator = 325, /* general_function_declarator  */
  YYSYMBOL_declaration_specifier = 326,    /* declaration_specifier  */
  YYSYMBOL_invalid_types = 327,            /* invalid_types  */
  YYSYMBOL_declaration_specifier_nobody = 328, /* declaration_specifier_nobody  */
  YYSYMBOL_type_specifier = 329,           /* type_specifier  */
  YYSYMBOL_type_specifier_nobody = 330,    /* type_specifier_nobody  */
  YYSYMBOL_type_qualifier_list_opt = 331,  /* type_qualifier_list_opt  */
  YYSYMBOL_type_qualifier_list = 332,      /* type_qualifier_list  */
  YYSYMBOL_type_qualifier = 333,           /* type_qualifier  */
  YYSYMBOL_type_qualifier_name = 334,      /* type_qualifier_name  */
  YYSYMBOL_forall = 335,                   /* forall  */
  YYSYMBOL_declaration_qualifier_list = 336, /* declaration_qualifier_list  */
  YYSYMBOL_storage_class_list = 337,       /* storage_class_list  */
  YYSYMBOL_storage_class = 338,            /* storage_class  */
  YYSYMBOL_basic_type_name = 339,          /* basic_type_name  */
  YYSYMBOL_basic_type_name_type = 340,     /* basic_type_name_type  */
  YYSYMBOL_vtable_opt = 341,               /* vtable_opt  */
  YYSYMBOL_vtable = 342,                   /* vtable  */
  YYSYMBOL_default_opt = 343,              /* default_opt  */
  YYSYMBOL_basic_declaration_specifier = 344, /* basic_declaration_specifier  */
  YYSYMBOL_basic_type_specifier = 345,     /* basic_type_specifier  */
  YYSYMBOL_direct_type = 346,              /* direct_type  */
  YYSYMBOL_indirect_type = 347,            /* indirect_type  */
  YYSYMBOL_sue_declaration_specifier = 348, /* sue_declaration_specifier  */
  YYSYMBOL_sue_type_specifier = 349,       /* sue_type_specifier  */
  YYSYMBOL_350_1 = 350,                    /* $@1  */
  YYSYMBOL_sue_declaration_specifier_nobody = 351, /* sue_declaration_specifier_nobody  */
  YYSYMBOL_sue_type_specifier_nobody = 352, /* sue_type_specifier_nobody  */
  YYSYMBOL_type_declaration_specifier = 353, /* type_declaration_specifier  */
  YYSYMBOL_type_type_specifier = 354,      /* type_type_specifier  */
  YYSYMBOL_type_name = 355,                /* type_name  */
  YYSYMBOL_typegen_name = 356,             /* typegen_name  */
  YYSYMBOL_elaborated_type = 357,          /* elaborated_type  */
  YYSYMBOL_elaborated_type_nobody = 358,   /* elaborated_type_nobody  */
  YYSYMBOL_aggregate_type = 359,           /* aggregate_type  */
  YYSYMBOL_360_2 = 360,                    /* $@2  */
  YYSYMBOL_361_3 = 361,                    /* $@3  */
  YYSYMBOL_362_4 = 362,                    /* $@4  */
  YYSYMBOL_363_5 = 363,                    /* $@5  */
  YYSYMBOL_type_parameters_opt = 364,      /* type_parameters_opt  */
  YYSYMBOL_aggregate_type_nobody = 365,    /* aggregate_type_nobody  */
  YYSYMBOL_aggregate_key = 366,            /* aggregate_key  */
  YYSYMBOL_aggregate_data = 367,           /* aggregate_data  */
  YYSYMBOL_aggregate_control = 368,        /* aggregate_control  */
  YYSYMBOL_field_declaration_list_opt = 369, /* field_declaration_list_opt  */
  YYSYMBOL_field_declaration = 370,        /* field_declaration  */
  YYSYMBOL_field_declaring_list_opt = 371, /* field_declaring_list_opt  */
  YYSYMBOL_field_declaring_list = 372,     /* field_declaring_list  */
  YYSYMBOL_field_declarator = 373,         /* field_declarator  */
  YYSYMBOL_field_abstract_list_opt = 374,  /* field_abstract_list_opt  */
  YYSYMBOL_field_abstract = 375,           /* field_abstract  */
  YYSYMBOL_cfa_field_declaring_list = 376, /* cfa_field_declaring_list  */
  YYSYMBOL_cfa_field_abstract_list = 377,  /* cfa_field_abstract_list  */
  YYSYMBOL_bit_subrange_size_opt = 378,    /* bit_subrange_size_opt  */
  YYSYMBOL_bit_subrange_size = 379,        /* bit_subrange_size  */
  YYSYMBOL_enum_type = 380,                /* enum_type  */
  YYSYMBOL_381_6 = 381,                    /* $@6  */
  YYSYMBOL_382_7 = 382,                    /* $@7  */
  YYSYMBOL_enumerator_type = 383,          /* enumerator_type  */
  YYSYMBOL_hide_opt = 384,                 /* hide_opt  */
  YYSYMBOL_enum_type_nobody = 385,         /* enum_type_nobody  */
  YYSYMBOL_enumerator_list = 386,          /* enumerator_list  */
  YYSYMBOL_visible_hide_opt = 387,         /* visible_hide_opt  */
  YYSYMBOL_enumerator_value_opt = 388,     /* enumerator_value_opt  */
  YYSYMBOL_parameter_list_ellipsis_opt = 389, /* parameter_list_ellipsis_opt  */
  YYSYMBOL_parameter_list = 390,           /* parameter_list  */
  YYSYMBOL_cfa_parameter_list_ellipsis_opt = 391, /* cfa_parameter_list_ellipsis_opt  */
  YYSYMBOL_cfa_parameter_list = 392,       /* cfa_parameter_list  */
  YYSYMBOL_cfa_abstract_parameter_list = 393, /* cfa_abstract_parameter_list  */
  YYSYMBOL_parameter_declaration = 394,    /* parameter_declaration  */
  YYSYMBOL_abstract_parameter_declaration = 395, /* abstract_parameter_declaration  */
  YYSYMBOL_cfa_parameter_declaration = 396, /* cfa_parameter_declaration  */
  YYSYMBOL_cfa_abstract_parameter_declaration = 397, /* cfa_abstract_parameter_declaration  */
  YYSYMBOL_identifier_list = 398,          /* identifier_list  */
  YYSYMBOL_type_no_function = 399,         /* type_no_function  */
  YYSYMBOL_type = 400,                     /* type  */
  YYSYMBOL_initializer_opt = 401,          /* initializer_opt  */
  YYSYMBOL_initializer = 402,              /* initializer  */
  YYSYMBOL_initializer_list_opt = 403,     /* initializer_list_opt  */
  YYSYMBOL_designation = 404,              /* designation  */
  YYSYMBOL_designator_list = 405,          /* designator_list  */
  YYSYMBOL_designator = 406,               /* designator  */
  YYSYMBOL_type_parameter_list = 407,      /* type_parameter_list  */
  YYSYMBOL_type_initializer_opt = 408,     /* type_initializer_opt  */
  YYSYMBOL_type_parameter = 409,           /* type_parameter  */
  YYSYMBOL_410_8 = 410,                    /* $@8  */
  YYSYMBOL_411_9 = 411,                    /* $@9  */
  YYSYMBOL_new_type_class = 412,           /* new_type_class  */
  YYSYMBOL_type_class = 413,               /* type_class  */
  YYSYMBOL_assertion_list_opt = 414,       /* assertion_list_opt  */
  YYSYMBOL_assertion_list = 415,           /* assertion_list  */
  YYSYMBOL_assertion = 416,                /* assertion  */
  YYSYMBOL_type_list = 417,                /* type_list  */
  YYSYMBOL_type_declaring_list = 418,      /* type_declaring_list  */
  YYSYMBOL_type_declarator = 419,          /* type_declarator  */
  YYSYMBOL_type_declarator_name = 420,     /* type_declarator_name  */
  YYSYMBOL_trait_specifier = 421,          /* trait_specifier  */
  YYSYMBOL_trait_declaration_list = 422,   /* trait_declaration_list  */
  YYSYMBOL_trait_declaration = 423,        /* trait_declaration  */
  YYSYMBOL_cfa_trait_declaring_list = 424, /* cfa_trait_declaring_list  */
  YYSYMBOL_trait_declaring_list = 425,     /* trait_declaring_list  */
  YYSYMBOL_translation_unit = 426,         /* translation_unit  */
  YYSYMBOL_top_definition_list = 427,      /* top_definition_list  */
  YYSYMBOL_external_definition_list_opt = 428, /* external_definition_list_opt  */
  YYSYMBOL_external_definition_list = 429, /* external_definition_list  */
  YYSYMBOL_up = 430,                       /* up  */
  YYSYMBOL_down = 431,                     /* down  */
  YYSYMBOL_external_definition = 432,      /* external_definition  */
  YYSYMBOL_433_10 = 433,                   /* $@10  */
  YYSYMBOL_434_11 = 434,                   /* $@11  */
  YYSYMBOL_435_12 = 435,                   /* $@12  */
  YYSYMBOL_436_13 = 436,                   /* $@13  */
  YYSYMBOL_437_14 = 437,                   /* $@14  */
  YYSYMBOL_external_function_definition = 438, /* external_function_definition  */
  YYSYMBOL_with_clause_opt = 439,          /* with_clause_opt  */
  YYSYMBOL_function_definition = 440,      /* function_definition  */
  YYSYMBOL_declarator = 441,               /* declarator  */
  YYSYMBOL_subrange = 442,                 /* subrange  */
  YYSYMBOL_asm_name_opt = 443,             /* asm_name_opt  */
  YYSYMBOL_attribute_list_opt = 444,       /* attribute_list_opt  */
  YYSYMBOL_attribute_list = 445,           /* attribute_list  */
  YYSYMBOL_attribute = 446,                /* attribute  */
  YYSYMBOL_attribute_name_list = 447,      /* attribute_name_list  */
  YYSYMBOL_attribute_name = 448,           /* attribute_name  */
  YYSYMBOL_attr_name = 449,                /* attr_name  */
  YYSYMBOL_paren_identifier = 450,         /* paren_identifier  */
  YYSYMBOL_variable_declarator = 451,      /* variable_declarator  */
  YYSYMBOL_variable_ptr = 452,             /* variable_ptr  */
  YYSYMBOL_variable_array = 453,           /* variable_array  */
  YYSYMBOL_variable_function = 454,        /* variable_function  */
  YYSYMBOL_function_declarator = 455,      /* function_declarator  */
  YYSYMBOL_function_no_ptr = 456,          /* function_no_ptr  */
  YYSYMBOL_function_ptr = 457,             /* function_ptr  */
  YYSYMBOL_function_array = 458,           /* function_array  */
  YYSYMBOL_KR_function_declarator = 459,   /* KR_function_declarator  */
  YYSYMBOL_KR_function_no_ptr = 460,       /* KR_function_no_ptr  */
  YYSYMBOL_KR_function_ptr = 461,          /* KR_function_ptr  */
  YYSYMBOL_KR_function_array = 462,        /* KR_function_array  */
  YYSYMBOL_paren_type = 463,               /* paren_type  */
  YYSYMBOL_variable_type_redeclarator = 464, /* variable_type_redeclarator  */
  YYSYMBOL_variable_type_ptr = 465,        /* variable_type_ptr  */
  YYSYMBOL_variable_type_array = 466,      /* variable_type_array  */
  YYSYMBOL_variable_type_function = 467,   /* variable_type_function  */
  YYSYMBOL_function_type_redeclarator = 468, /* function_type_redeclarator  */
  YYSYMBOL_function_type_no_ptr = 469,     /* function_type_no_ptr  */
  YYSYMBOL_function_type_ptr = 470,        /* function_type_ptr  */
  YYSYMBOL_function_type_array = 471,      /* function_type_array  */
  YYSYMBOL_identifier_parameter_declarator = 472, /* identifier_parameter_declarator  */
  YYSYMBOL_identifier_parameter_ptr = 473, /* identifier_parameter_ptr  */
  YYSYMBOL_identifier_parameter_array = 474, /* identifier_parameter_array  */
  YYSYMBOL_identifier_parameter_function = 475, /* identifier_parameter_function  */
  YYSYMBOL_type_parameter_redeclarator = 476, /* type_parameter_redeclarator  */
  YYSYMBOL_typedef_name = 477,             /* typedef_name  */
  YYSYMBOL_type_parameter_ptr = 478,       /* type_parameter_ptr  */
  YYSYMBOL_type_parameter_array = 479,     /* type_parameter_array  */
  YYSYMBOL_type_parameter_function = 480,  /* type_parameter_function  */
  YYSYMBOL_abstract_declarator = 481,      /* abstract_declarator  */
  YYSYMBOL_abstract_ptr = 482,             /* abstract_ptr  */
  YYSYMBOL_abstract_array = 483,           /* abstract_array  */
  YYSYMBOL_abstract_function = 484,        /* abstract_function  */
  YYSYMBOL_array_dimension = 485,          /* array_dimension  */
  YYSYMBOL_array_type_list = 486,          /* array_type_list  */
  YYSYMBOL_upupeq = 487,                   /* upupeq  */
  YYSYMBOL_multi_array_dimension = 488,    /* multi_array_dimension  */
  YYSYMBOL_abstract_parameter_declarator_opt = 489, /* abstract_parameter_declarator_opt  */
  YYSYMBOL_abstract_parameter_declarator = 490, /* abstract_parameter_declarator  */
  YYSYMBOL_abstract_parameter_ptr = 491,   /* abstract_parameter_ptr  */
  YYSYMBOL_abstract_parameter_array = 492, /* abstract_parameter_array  */
  YYSYMBOL_abstract_parameter_function = 493, /* abstract_parameter_function  */
  YYSYMBOL_array_parameter_dimension = 494, /* array_parameter_dimension  */
  YYSYMBOL_array_parameter_1st_dimension = 495, /* array_parameter_1st_dimension  */
  YYSYMBOL_variable_abstract_declarator = 496, /* variable_abstract_declarator  */
  YYSYMBOL_variable_abstract_ptr = 497,    /* variable_abstract_ptr  */
  YYSYMBOL_variable_abstract_array = 498,  /* variable_abstract_array  */
  YYSYMBOL_variable_abstract_function = 499, /* variable_abstract_function  */
  YYSYMBOL_cfa_identifier_parameter_declarator_tuple = 500, /* cfa_identifier_parameter_declarator_tuple  */
  YYSYMBOL_cfa_identifier_parameter_declarator_no_tuple = 501, /* cfa_identifier_parameter_declarator_no_tuple  */
  YYSYMBOL_cfa_identifier_parameter_ptr = 502, /* cfa_identifier_parameter_ptr  */
  YYSYMBOL_cfa_identifier_parameter_array = 503, /* cfa_identifier_parameter_array  */
  YYSYMBOL_cfa_array_parameter_1st_dimension = 504, /* cfa_array_parameter_1st_dimension  */
  YYSYMBOL_cfa_abstract_declarator_tuple = 505, /* cfa_abstract_declarator_tuple  */
  YYSYMBOL_cfa_abstract_declarator_no_tuple = 506, /* cfa_abstract_declarator_no_tuple  */
  YYSYMBOL_cfa_abstract_ptr = 507,         /* cfa_abstract_ptr  */
  YYSYMBOL_cfa_abstract_array = 508,       /* cfa_abstract_array  */
  YYSYMBOL_cfa_abstract_tuple = 509,       /* cfa_abstract_tuple  */
  YYSYMBOL_cfa_abstract_function = 510,    /* cfa_abstract_function  */
  YYSYMBOL_comma_opt = 511,                /* comma_opt  */
  YYSYMBOL_default_initializer_opt = 512   /* default_initializer_opt  */
};
typedef enum yysymbol_kind_t yysymbol_kind_t;




#ifdef short
# undef short
#endif

/* On compilers that do not define __PTRDIFF_MAX__ etc., make sure
   <limits.h> and (if available) <stdint.h> are included
   so that the code can choose integer types of a good width.  */

#ifndef __PTRDIFF_MAX__
# include <limits.h> /* INFRINGES ON USER NAME SPACE */
# if defined __STDC_VERSION__ && 199901 <= __STDC_VERSION__
#  include <stdint.h> /* INFRINGES ON USER NAME SPACE */
#  define YY_STDINT_H
# endif
#endif

/* Narrow types that promote to a signed type and that can represent a
   signed or unsigned integer of at least N bits.  In tables they can
   save space and decrease cache pressure.  Promoting to a signed type
   helps avoid bugs in integer arithmetic.  */

#ifdef __INT_LEAST8_MAX__
typedef __INT_LEAST8_TYPE__ yytype_int8;
#elif defined YY_STDINT_H
typedef int_least8_t yytype_int8;
#else
typedef signed char yytype_int8;
#endif

#ifdef __INT_LEAST16_MAX__
typedef __INT_LEAST16_TYPE__ yytype_int16;
#elif defined YY_STDINT_H
typedef int_least16_t yytype_int16;
#else
typedef short yytype_int16;
#endif

/* Work around bug in HP-UX 11.23, which defines these macros
   incorrectly for preprocessor constants.  This workaround can likely
   be removed in 2023, as HPE has promised support for HP-UX 11.23
   (aka HP-UX 11i v2) only through the end of 2022; see Table 2 of
   <https://h20195.www2.hpe.com/V2/getpdf.aspx/4AA4-7673ENW.pdf>.  */
#ifdef __hpux
# undef UINT_LEAST8_MAX
# undef UINT_LEAST16_MAX
# define UINT_LEAST8_MAX 255
# define UINT_LEAST16_MAX 65535
#endif

#if defined __UINT_LEAST8_MAX__ && __UINT_LEAST8_MAX__ <= __INT_MAX__
typedef __UINT_LEAST8_TYPE__ yytype_uint8;
#elif (!defined __UINT_LEAST8_MAX__ && defined YY_STDINT_H \
       && UINT_LEAST8_MAX <= INT_MAX)
typedef uint_least8_t yytype_uint8;
#elif !defined __UINT_LEAST8_MAX__ && UCHAR_MAX <= INT_MAX
typedef unsigned char yytype_uint8;
#else
typedef short yytype_uint8;
#endif

#if defined __UINT_LEAST16_MAX__ && __UINT_LEAST16_MAX__ <= __INT_MAX__
typedef __UINT_LEAST16_TYPE__ yytype_uint16;
#elif (!defined __UINT_LEAST16_MAX__ && defined YY_STDINT_H \
       && UINT_LEAST16_MAX <= INT_MAX)
typedef uint_least16_t yytype_uint16;
#elif !defined __UINT_LEAST16_MAX__ && USHRT_MAX <= INT_MAX
typedef unsigned short yytype_uint16;
#else
typedef int yytype_uint16;
#endif

#ifndef YYPTRDIFF_T
# if defined __PTRDIFF_TYPE__ && defined __PTRDIFF_MAX__
#  define YYPTRDIFF_T __PTRDIFF_TYPE__
#  define YYPTRDIFF_MAXIMUM __PTRDIFF_MAX__
# elif defined PTRDIFF_MAX
#  ifndef ptrdiff_t
#   include <stddef.h> /* INFRINGES ON USER NAME SPACE */
#  endif
#  define YYPTRDIFF_T ptrdiff_t
#  define YYPTRDIFF_MAXIMUM PTRDIFF_MAX
# else
#  define YYPTRDIFF_T long
#  define YYPTRDIFF_MAXIMUM LONG_MAX
# endif
#endif

#ifndef YYSIZE_T
# ifdef __SIZE_TYPE__
#  define YYSIZE_T __SIZE_TYPE__
# elif defined size_t
#  define YYSIZE_T size_t
# elif defined __STDC_VERSION__ && 199901 <= __STDC_VERSION__
#  include <stddef.h> /* INFRINGES ON USER NAME SPACE */
#  define YYSIZE_T size_t
# else
#  define YYSIZE_T unsigned
# endif
#endif

#define YYSIZE_MAXIMUM                                  \
  YY_CAST (YYPTRDIFF_T,                                 \
           (YYPTRDIFF_MAXIMUM < YY_CAST (YYSIZE_T, -1)  \
            ? YYPTRDIFF_MAXIMUM                         \
            : YY_CAST (YYSIZE_T, -1)))

#define YYSIZEOF(X) YY_CAST (YYPTRDIFF_T, sizeof (X))


/* Stored state numbers (used for stacks). */
typedef yytype_int16 yy_state_t;

/* State numbers in computations.  */
typedef int yy_state_fast_t;

#ifndef YY_
# if defined YYENABLE_NLS && YYENABLE_NLS
#  if ENABLE_NLS
#   include <libintl.h> /* INFRINGES ON USER NAME SPACE */
#   define YY_(Msgid) dgettext ("bison-runtime", Msgid)
#  endif
# endif
# ifndef YY_
#  define YY_(Msgid) Msgid
# endif
#endif


#ifndef YY_ATTRIBUTE_PURE
# if defined __GNUC__ && 2 < __GNUC__ + (96 <= __GNUC_MINOR__)
#  define YY_ATTRIBUTE_PURE __attribute__ ((__pure__))
# else
#  define YY_ATTRIBUTE_PURE
# endif
#endif

#ifndef YY_ATTRIBUTE_UNUSED
# if defined __GNUC__ && 2 < __GNUC__ + (7 <= __GNUC_MINOR__)
#  define YY_ATTRIBUTE_UNUSED __attribute__ ((__unused__))
# else
#  define YY_ATTRIBUTE_UNUSED
# endif
#endif

/* Suppress unused-variable warnings by "using" E.  */
#if ! defined lint || defined __GNUC__
# define YY_USE(E) ((void) (E))
#else
# define YY_USE(E) /* empty */
#endif

/* Suppress an incorrect diagnostic about yylval being uninitialized.  */
#if defined __GNUC__ && ! defined __ICC && 406 <= __GNUC__ * 100 + __GNUC_MINOR__
# if __GNUC__ * 100 + __GNUC_MINOR__ < 407
#  define YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN                           \
    _Pragma ("GCC diagnostic push")                                     \
    _Pragma ("GCC diagnostic ignored \"-Wuninitialized\"")
# else
#  define YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN                           \
    _Pragma ("GCC diagnostic push")                                     \
    _Pragma ("GCC diagnostic ignored \"-Wuninitialized\"")              \
    _Pragma ("GCC diagnostic ignored \"-Wmaybe-uninitialized\"")
# endif
# define YY_IGNORE_MAYBE_UNINITIALIZED_END      \
    _Pragma ("GCC diagnostic pop")
#else
# define YY_INITIAL_VALUE(Value) Value
#endif
#ifndef YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
# define YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
# define YY_IGNORE_MAYBE_UNINITIALIZED_END
#endif
#ifndef YY_INITIAL_VALUE
# define YY_INITIAL_VALUE(Value) /* Nothing. */
#endif

#if defined __cplusplus && defined __GNUC__ && ! defined __ICC && 6 <= __GNUC__
# define YY_IGNORE_USELESS_CAST_BEGIN                          \
    _Pragma ("GCC diagnostic push")                            \
    _Pragma ("GCC diagnostic ignored \"-Wuseless-cast\"")
# define YY_IGNORE_USELESS_CAST_END            \
    _Pragma ("GCC diagnostic pop")
#endif
#ifndef YY_IGNORE_USELESS_CAST_BEGIN
# define YY_IGNORE_USELESS_CAST_BEGIN
# define YY_IGNORE_USELESS_CAST_END
#endif


#define YY_ASSERT(E) ((void) (0 && (E)))

#if 1

/* The parser invokes alloca or malloc; define the necessary symbols.  */

# ifdef YYSTACK_USE_ALLOCA
#  if YYSTACK_USE_ALLOCA
#   ifdef __GNUC__
#    define YYSTACK_ALLOC __builtin_alloca
#   elif defined __BUILTIN_VA_ARG_INCR
#    include <alloca.h> /* INFRINGES ON USER NAME SPACE */
#   elif defined _AIX
#    define YYSTACK_ALLOC __alloca
#   elif defined _MSC_VER
#    include <malloc.h> /* INFRINGES ON USER NAME SPACE */
#    define alloca _alloca
#   else
#    define YYSTACK_ALLOC alloca
#    if ! defined _ALLOCA_H && ! defined EXIT_SUCCESS
#     include <stdlib.h> /* INFRINGES ON USER NAME SPACE */
      /* Use EXIT_SUCCESS as a witness for stdlib.h.  */
#     ifndef EXIT_SUCCESS
#      define EXIT_SUCCESS 0
#     endif
#    endif
#   endif
#  endif
# endif

# ifdef YYSTACK_ALLOC
   /* Pacify GCC's 'empty if-body' warning.  */
#  define YYSTACK_FREE(Ptr) do { /* empty */; } while (0)
#  ifndef YYSTACK_ALLOC_MAXIMUM
    /* The OS might guarantee only one guard page at the bottom of the stack,
       and a page size can be as small as 4096 bytes.  So we cannot safely
       invoke alloca (N) if N exceeds 4096.  Use a slightly smaller number
       to allow for a few compiler-allocated temporary stack slots.  */
#   define YYSTACK_ALLOC_MAXIMUM 4032 /* reasonable circa 2006 */
#  endif
# else
#  define YYSTACK_ALLOC YYMALLOC
#  define YYSTACK_FREE YYFREE
#  ifndef YYSTACK_ALLOC_MAXIMUM
#   define YYSTACK_ALLOC_MAXIMUM YYSIZE_MAXIMUM
#  endif
#  if (defined __cplusplus && ! defined EXIT_SUCCESS \
       && ! ((defined YYMALLOC || defined malloc) \
             && (defined YYFREE || defined free)))
#   include <stdlib.h> /* INFRINGES ON USER NAME SPACE */
#   ifndef EXIT_SUCCESS
#    define EXIT_SUCCESS 0
#   endif
#  endif
#  ifndef YYMALLOC
#   define YYMALLOC malloc
#   if ! defined malloc && ! defined EXIT_SUCCESS
void *malloc (YYSIZE_T); /* INFRINGES ON USER NAME SPACE */
#   endif
#  endif
#  ifndef YYFREE
#   define YYFREE free
#   if ! defined free && ! defined EXIT_SUCCESS
void free (void *); /* INFRINGES ON USER NAME SPACE */
#   endif
#  endif
# endif
#endif /* 1 */

#if (! defined yyoverflow \
     && (! defined __cplusplus \
         || (defined YYLTYPE_IS_TRIVIAL && YYLTYPE_IS_TRIVIAL \
             && defined YYSTYPE_IS_TRIVIAL && YYSTYPE_IS_TRIVIAL)))

/* A type that is properly aligned for any stack member.  */
union yyalloc
{
  yy_state_t yyss_alloc;
  YYSTYPE yyvs_alloc;
  YYLTYPE yyls_alloc;
};

/* The size of the maximum gap between one aligned stack and the next.  */
# define YYSTACK_GAP_MAXIMUM (YYSIZEOF (union yyalloc) - 1)

/* The size of an array large to enough to hold all stacks, each with
   N elements.  */
# define YYSTACK_BYTES(N) \
     ((N) * (YYSIZEOF (yy_state_t) + YYSIZEOF (YYSTYPE) \
             + YYSIZEOF (YYLTYPE)) \
      + 2 * YYSTACK_GAP_MAXIMUM)

# define YYCOPY_NEEDED 1

/* Relocate STACK from its old location to the new one.  The
   local variables YYSIZE and YYSTACKSIZE give the old and new number of
   elements in the stack, and YYPTR gives the new location of the
   stack.  Advance YYPTR to a properly aligned location for the next
   stack.  */
# define YYSTACK_RELOCATE(Stack_alloc, Stack)                           \
    do                                                                  \
      {                                                                 \
        YYPTRDIFF_T yynewbytes;                                         \
        YYCOPY (&yyptr->Stack_alloc, Stack, yysize);                    \
        Stack = &yyptr->Stack_alloc;                                    \
        yynewbytes = yystacksize * YYSIZEOF (*Stack) + YYSTACK_GAP_MAXIMUM; \
        yyptr += yynewbytes / YYSIZEOF (*yyptr);                        \
      }                                                                 \
    while (0)

#endif

#if defined YYCOPY_NEEDED && YYCOPY_NEEDED
/* Copy COUNT objects from SRC to DST.  The source and destination do
   not overlap.  */
# ifndef YYCOPY
#  if defined __GNUC__ && 1 < __GNUC__
#   define YYCOPY(Dst, Src, Count) \
      __builtin_memcpy (Dst, Src, YY_CAST (YYSIZE_T, (Count)) * sizeof (*(Src)))
#  else
#   define YYCOPY(Dst, Src, Count)              \
      do                                        \
        {                                       \
          YYPTRDIFF_T yyi;                      \
          for (yyi = 0; yyi < (Count); yyi++)   \
            (Dst)[yyi] = (Src)[yyi];            \
        }                                       \
      while (0)
#  endif
# endif
#endif /* !YYCOPY_NEEDED */

/* YYFINAL -- State number of the termination state.  */
#define YYFINAL  29
/* YYLAST -- Last index in YYTABLE.  */
#define YYLAST   33549

/* YYNTOKENS -- Number of terminals.  */
#define YYNTOKENS  195
/* YYNNTS -- Number of nonterminals.  */
#define YYNNTS  318
/* YYNRULES -- Number of rules.  */
#define YYNRULES  1169
/* YYNSTATES -- Number of states.  */
#define YYNSTATES  2289

/* YYMAXUTOK -- Last valid token kind.  */
#define YYMAXUTOK   422


/* YYTRANSLATE(TOKEN-NUM) -- Symbol number corresponding to TOKEN-NUM
   as returned by yylex, with out-of-bounds checking.  */
#define YYTRANSLATE(YYX)                                \
  (0 <= (YYX) && (YYX) <= YYMAXUTOK                     \
   ? YY_CAST (yysymbol_kind_t, yytranslate[YYX])        \
   : YYSYMBOL_YYUNDEF)

/* YYTRANSLATE[TOKEN-NUM] -- Symbol number corresponding to TOKEN-NUM
   as returned by yylex.  */
static const yytype_uint8 yytranslate[] =
{
       0,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,   184,     2,     2,     2,   188,   180,     2,
     169,   171,   181,   182,   175,   183,   172,   187,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,   176,   194,
     189,   193,   190,   192,   170,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,   173,   186,   174,   179,     2,   178,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,   177,   191,   168,   185,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     1,     2,     3,     4,
       5,     6,     7,     8,     9,    10,    11,    12,    13,    14,
      15,    16,    17,    18,    19,    20,    21,    22,    23,    24,
      25,    26,    27,    28,    29,    30,    31,    32,    33,    34,
      35,    36,    37,    38,    39,    40,    41,    42,    43,    44,
      45,    46,    47,    48,    49,    50,    51,    52,    53,    54,
      55,    56,    57,    58,    59,    60,    61,    62,    63,    64,
      65,    66,    67,    68,    69,    70,    71,    72,    73,    74,
      75,    76,    77,    78,    79,    80,    81,    82,    83,    84,
      85,    86,    87,    88,    89,    90,    91,    92,    93,    94,
      95,    96,    97,    98,    99,   100,   101,   102,   103,   104,
     105,   106,   107,   108,   109,   110,   111,   112,   113,   114,
     115,   116,   117,   118,   119,   120,   121,   122,   123,   124,
     125,   126,   127,   128,   129,   130,   131,   132,   133,   134,
     135,   136,   137,   138,   139,   140,   141,   142,   143,   144,
     145,   146,   147,   148,   149,   150,   151,   152,   153,   154,
     155,   156,   157,   158,   159,   160,   161,   162,   163,   164,
     165,   166,   167
};

#if YYDEBUG
/* YYRLINE[YYN] -- Source line where rule number YYN was defined.  */
static const yytype_int16 yyrline[] =
{
       0,   752,   752,   758,   762,   766,   773,   774,   775,   776,
     777,   781,   782,   783,   784,   785,   786,   787,   788,   792,
     793,   797,   798,   803,   804,   805,   809,   813,   814,   825,
     827,   829,   831,   832,   834,   836,   838,   840,   850,   852,
     854,   856,   858,   860,   865,   866,   877,   882,   887,   888,
     893,   895,   897,   903,   905,   907,   909,   911,   931,   934,
     936,   938,   940,   942,   944,   946,   948,   950,   952,   954,
     956,   965,   966,   970,   971,   973,   975,   977,   979,   981,
     986,   988,   990,   992,   998,   999,  1007,  1010,  1011,  1013,
    1018,  1034,  1036,  1038,  1040,  1042,  1044,  1046,  1049,  1055,
    1057,  1060,  1062,  1067,  1069,  1074,  1075,  1079,  1080,  1082,
    1086,  1087,  1088,  1089,  1093,  1094,  1096,  1098,  1100,  1102,
    1104,  1106,  1108,  1115,  1116,  1117,  1118,  1122,  1123,  1127,
    1128,  1133,  1134,  1136,  1138,  1143,  1144,  1146,  1151,  1152,
    1154,  1159,  1160,  1162,  1164,  1166,  1171,  1172,  1174,  1179,
    1180,  1185,  1186,  1191,  1192,  1197,  1198,  1203,  1204,  1209,
    1210,  1212,  1217,  1222,  1223,  1227,  1229,  1234,  1237,  1240,
    1245,  1246,  1254,  1260,  1261,  1265,  1266,  1270,  1271,  1275,
    1276,  1277,  1278,  1279,  1280,  1281,  1282,  1283,  1284,  1285,
    1291,  1294,  1296,  1298,  1300,  1305,  1306,  1308,  1310,  1315,
    1316,  1322,  1323,  1329,  1330,  1331,  1332,  1333,  1334,  1335,
    1336,  1337,  1338,  1339,  1340,  1341,  1342,  1344,  1345,  1351,
    1353,  1363,  1365,  1373,  1374,  1379,  1381,  1383,  1385,  1387,
    1389,  1394,  1396,  1398,  1408,  1437,  1440,  1442,  1444,  1455,
    1457,  1459,  1465,  1470,  1472,  1474,  1479,  1481,  1483,  1485,
    1493,  1494,  1496,  1500,  1502,  1506,  1508,  1509,  1511,  1513,
    1518,  1519,  1523,  1528,  1529,  1533,  1535,  1540,  1542,  1547,
    1549,  1551,  1553,  1558,  1560,  1562,  1564,  1569,  1571,  1576,
    1577,  1599,  1601,  1605,  1608,  1610,  1613,  1615,  1618,  1620,
    1625,  1631,  1633,  1638,  1643,  1645,  1647,  1649,  1651,  1656,
    1658,  1661,  1663,  1668,  1674,  1677,  1680,  1682,  1687,  1693,
    1695,  1700,  1706,  1709,  1711,  1714,  1716,  1721,  1728,  1731,
    1733,  1738,  1744,  1746,  1751,  1757,  1760,  1764,  1775,  1780,
    1785,  1796,  1798,  1800,  1802,  1807,  1809,  1813,  1815,  1817,
    1819,  1824,  1826,  1831,  1833,  1835,  1837,  1840,  1844,  1847,
    1851,  1853,  1855,  1857,  1859,  1861,  1863,  1865,  1867,  1869,
    1871,  1876,  1882,  1890,  1895,  1896,  1900,  1901,  1906,  1910,
    1911,  1914,  1916,  1921,  1924,  1926,  1928,  1931,  1933,  1938,
    1943,  1944,  1948,  1953,  1955,  1960,  1962,  1967,  1969,  1971,
    1976,  1981,  1986,  1991,  1993,  1995,  2000,  2002,  2008,  2009,
    2013,  2014,  2015,  2016,  2020,  2025,  2026,  2028,  2030,  2032,
    2036,  2040,  2041,  2045,  2047,  2049,  2051,  2053,  2059,  2060,
    2066,  2067,  2071,  2072,  2077,  2079,  2088,  2089,  2091,  2096,
    2098,  2106,  2107,  2111,  2113,  2119,  2120,  2124,  2126,  2130,
    2132,  2136,  2137,  2141,  2142,  2146,  2148,  2150,  2154,  2156,
    2171,  2172,  2173,  2174,  2176,  2180,  2182,  2186,  2193,  2195,
    2197,  2199,  2207,  2209,  2214,  2215,  2217,  2219,  2221,  2231,
    2233,  2245,  2248,  2253,  2255,  2261,  2266,  2271,  2282,  2289,
    2294,  2296,  2298,  2304,  2306,  2311,  2313,  2314,  2315,  2331,
    2333,  2336,  2338,  2341,  2346,  2347,  2351,  2352,  2353,  2354,
    2363,  2364,  2365,  2374,  2375,  2376,  2380,  2381,  2382,  2391,
    2392,  2393,  2398,  2399,  2408,  2410,  2415,  2420,  2422,  2424,
    2426,  2433,  2438,  2443,  2444,  2446,  2456,  2458,  2463,  2465,
    2467,  2469,  2471,  2473,  2476,  2478,  2480,  2485,  2491,  2493,
    2495,  2497,  2499,  2501,  2503,  2505,  2507,  2509,  2511,  2513,
    2515,  2517,  2519,  2521,  2524,  2526,  2528,  2530,  2532,  2534,
    2536,  2538,  2540,  2542,  2544,  2546,  2548,  2550,  2552,  2554,
    2556,  2558,  2563,  2564,  2568,  2574,  2575,  2581,  2582,  2584,
    2586,  2588,  2593,  2596,  2598,  2603,  2604,  2606,  2608,  2613,
    2615,  2617,  2619,  2621,  2623,  2628,  2629,  2631,  2633,  2638,
    2640,  2639,  2643,  2651,  2652,  2654,  2656,  2661,  2662,  2664,
    2669,  2671,  2673,  2675,  2680,  2682,  2684,  2689,  2691,  2693,
    2695,  2696,  2698,  2703,  2705,  2707,  2712,  2713,  2717,  2718,
    2725,  2724,  2729,  2728,  2738,  2737,  2748,  2747,  2757,  2762,
    2763,  2768,  2774,  2792,  2793,  2797,  2799,  2801,  2806,  2808,
    2810,  2812,  2817,  2819,  2824,  2826,  2835,  2836,  2841,  2843,
    2848,  2850,  2852,  2861,  2863,  2864,  2866,  2868,  2870,  2871,
    2876,  2877,  2881,  2882,  2887,  2889,  2892,  2895,  2902,  2903,
    2904,  2909,  2914,  2916,  2922,  2923,  2929,  2930,  2934,  2942,
    2949,  2962,  2961,  2965,  2968,  2967,  2976,  2980,  2984,  2986,
    2992,  2993,  2998,  3003,  3012,  3013,  3015,  3021,  3023,  3028,
    3029,  3035,  3036,  3037,  3046,  3047,  3049,  3050,  3055,  3056,
    3058,  3059,  3061,  3063,  3069,  3070,  3072,  3073,  3074,  3076,
    3078,  3085,  3086,  3088,  3090,  3095,  3096,  3105,  3107,  3112,
    3114,  3119,  3120,  3122,  3125,  3127,  3131,  3132,  3133,  3135,
    3137,  3145,  3147,  3152,  3153,  3155,  3159,  3160,  3162,  3163,
    3169,  3170,  3171,  3172,  3176,  3177,  3182,  3183,  3184,  3185,
    3186,  3200,  3201,  3206,  3207,  3212,  3214,  3216,  3218,  3220,
    3243,  3244,  3250,  3251,  3257,  3256,  3261,  3260,  3264,  3270,
    3273,  3283,  3284,  3286,  3290,  3295,  3297,  3299,  3301,  3307,
    3308,  3312,  3313,  3318,  3320,  3327,  3329,  3330,  3332,  3337,
    3339,  3341,  3346,  3348,  3353,  3358,  3366,  3371,  3373,  3378,
    3383,  3384,  3389,  3390,  3394,  3395,  3396,  3402,  3404,  3406,
    3412,  3414,  3418,  3420,  3431,  3432,  3436,  3438,  3443,  3447,
    3451,  3453,  3465,  3467,  3469,  3471,  3473,  3475,  3477,  3478,
    3483,  3486,  3485,  3497,  3496,  3509,  3508,  3522,  3521,  3535,
    3534,  3547,  3549,  3551,  3556,  3563,  3565,  3571,  3572,  3583,
    3590,  3595,  3601,  3604,  3607,  3611,  3617,  3620,  3623,  3628,
    3629,  3630,  3631,  3635,  3643,  3644,  3656,  3657,  3661,  3662,
    3667,  3669,  3671,  3673,  3678,  3679,  3685,  3686,  3688,  3693,
    3694,  3696,  3731,  3733,  3736,  3741,  3743,  3744,  3746,  3751,
    3753,  3755,  3757,  3759,  3764,  3766,  3768,  3770,  3772,  3774,
    3776,  3781,  3783,  3785,  3787,  3796,  3798,  3799,  3804,  3806,
    3808,  3810,  3812,  3817,  3819,  3821,  3823,  3825,  3830,  3832,
    3834,  3836,  3838,  3840,  3852,  3853,  3854,  3858,  3860,  3862,
    3864,  3866,  3871,  3873,  3875,  3877,  3879,  3884,  3886,  3888,
    3890,  3892,  3894,  3906,  3911,  3916,  3918,  3919,  3921,  3926,
    3928,  3930,  3932,  3934,  3939,  3941,  3943,  3945,  3947,  3949,
    3951,  3956,  3958,  3960,  3962,  3971,  3973,  3974,  3979,  3981,
    3983,  3985,  3987,  3992,  3994,  3996,  3998,  4000,  4005,  4007,
    4009,  4011,  4013,  4015,  4025,  4027,  4030,  4031,  4033,  4038,
    4040,  4042,  4044,  4049,  4051,  4053,  4055,  4060,  4062,  4064,
    4078,  4080,  4083,  4084,  4086,  4091,  4093,  4098,  4100,  4102,
    4104,  4109,  4111,  4116,  4118,  4135,  4136,  4138,  4143,  4145,
    4147,  4149,  4151,  4153,  4158,  4159,  4161,  4163,  4168,  4170,
    4172,  4178,  4180,  4183,  4186,  4193,  4195,  4204,  4206,  4208,
    4209,  4211,  4213,  4217,  4219,  4224,  4226,  4228,  4230,  4265,
    4266,  4270,  4271,  4274,  4276,  4281,  4283,  4285,  4287,  4289,
    4294,  4295,  4297,  4299,  4304,  4306,  4308,  4314,  4315,  4317,
    4326,  4329,  4331,  4334,  4336,  4338,  4352,  4353,  4355,  4360,
    4362,  4364,  4366,  4368,  4373,  4374,  4376,  4378,  4383,  4385,
    4393,  4394,  4395,  4400,  4401,  4402,  4408,  4410,  4412,  4414,
    4416,  4418,  4420,  4427,  4429,  4431,  4433,  4435,  4437,  4439,
    4441,  4443,  4445,  4448,  4450,  4452,  4454,  4456,  4461,  4463,
    4465,  4470,  4496,  4497,  4499,  4503,  4504,  4508,  4510,  4512,
    4514,  4516,  4518,  4520,  4527,  4529,  4531,  4533,  4535,  4537,
    4542,  4544,  4546,  4551,  4553,  4555,  4573,  4575,  4580,  4581
};
#endif

/** Accessing symbol of state STATE.  */
#define YY_ACCESSING_SYMBOL(State) YY_CAST (yysymbol_kind_t, yystos[State])

#if 1
/* The user-facing name of the symbol whose (internal) number is
   YYSYMBOL.  No bounds checking.  */
static const char *yysymbol_name (yysymbol_kind_t yysymbol) YY_ATTRIBUTE_UNUSED;

/* YYTNAME[SYMBOL-NUM] -- String name of the symbol SYMBOL-NUM.
   First, the terminals, then, starting at YYNTOKENS, nonterminals.  */
static const char *const yytname[] =
{
  "\"end of file\"", "error", "\"invalid token\"", "TYPEDEF", "EXTERN",
  "STATIC", "AUTO", "REGISTER", "THREADLOCALGCC", "THREADLOCALC11",
  "INLINE", "FORTRAN", "NORETURN", "CONST", "VOLATILE", "RESTRICT",
  "ATOMIC", "FORALL", "MUTEX", "VIRTUAL", "VTABLE", "COERCE", "VOID",
  "CHAR", "SHORT", "INT", "LONG", "FLOAT", "DOUBLE", "SIGNED", "UNSIGNED",
  "BOOL", "COMPLEX", "IMAGINARY", "INT128", "UINT128", "FLOAT80",
  "uuFLOAT128", "FLOAT16", "FLOAT32", "FLOAT32X", "FLOAT64", "FLOAT64X",
  "FLOAT128", "FLOAT128X", "FLOAT32X4", "FLOAT64X2", "SVFLOAT32",
  "SVFLOAT64", "SVBOOL", "DECIMAL32", "DECIMAL64", "DECIMAL128", "ZERO_T",
  "ONE_T", "SIZEOF", "TYPEOF", "VA_LIST", "VA_ARG", "AUTO_TYPE", "COUNTOF",
  "OFFSETOF", "BASETYPEOF", "TYPEID", "ENUM", "STRUCT", "UNION",
  "EXCEPTION", "GENERATOR", "COROUTINE", "MONITOR", "THREAD", "OTYPE",
  "FTYPE", "DTYPE", "TTYPE", "TRAIT", "LABEL", "SUSPEND", "ATTRIBUTE",
  "EXTENSION", "IF", "ELSE", "SWITCH", "CASE", "DEFAULT", "DO", "WHILE",
  "FOR", "BREAK", "CONTINUE", "GOTO", "RETURN", "ELIF", "CHOOSE",
  "FALLTHROUGH", "WITH", "WHEN", "WAITFOR", "WAITUNTIL", "CORUN", "COFOR",
  "DISABLE", "ENABLE", "TRY", "THROW", "THROWRESUME", "AT", "ASM",
  "ALIGNAS", "ALIGNOF", "__ALIGNOF", "GENERIC", "STATICASSERT",
  "IDENTIFIER", "TYPEDIMname", "TYPEDEFname", "TYPEGENname", "TIMEOUT",
  "WAND", "WOR", "CATCH", "RECOVER", "CATCHRESUME", "FIXUP", "FINALLY",
  "INTEGERconstant", "CHARACTERconstant", "STRINGliteral", "DIRECTIVE",
  "C23_ATTRIBUTE", "FLOATING_DECIMALconstant", "FLOATING_FRACTIONconstant",
  "FLOATINGconstant", "ARROW", "ICR", "DECR", "LS", "RS", "LE", "GE", "EQ",
  "NE", "ANDAND", "OROR", "ATTR", "ELLIPSIS", "EXPassign", "MULTassign",
  "DIVassign", "MODassign", "PLUSassign", "MINUSassign", "LSassign",
  "RSassign", "ANDassign", "ERassign", "ORassign", "ErangeUpLt",
  "ErangeUpLe", "ErangeEq", "ErangeNe", "ErangeDownGt", "ErangeDownGe",
  "ErangeDownEq", "ErangeDownNe", "ATassign", "THEN", "'}'", "'('", "'@'",
  "')'", "'.'", "'['", "']'", "','", "':'", "'{'", "'`'", "'^'", "'&'",
  "'*'", "'+'", "'-'", "'!'", "'~'", "'\\\\'", "'/'", "'%'", "'<'", "'>'",
  "'|'", "'?'", "'='", "';'", "$accept", "push", "recovery_push",
  "recovery_pop", "pop", "constant", "quasi_keyword", "identifier",
  "identifier_at", "identifier_or_type_name", "string_literal",
  "string_literal_list", "primary_expression", "generic_assoc_list",
  "generic_association", "postfix_expression", "field_name_list", "field",
  "field_name", "fraction_constants_opt", "unary_expression",
  "alignof_operator", "ptrref_operator", "unary_operator",
  "cast_expression", "qualifier_cast_list", "cast_modifier",
  "exponential_expression", "multiplicative_expression",
  "additive_expression", "shift_expression", "relational_expression",
  "equality_expression", "AND_expression", "exclusive_OR_expression",
  "inclusive_OR_expression", "logical_AND_expression",
  "logical_OR_expression", "conditional_expression", "constant_expression",
  "argument_expression_list_opt", "argument_expression_list",
  "argument_expression", "assignment_expression",
  "assignment_expression_opt", "assignment_operator",
  "simple_assignment_operator", "compound_assignment_operator", "tuple",
  "tuple_expression_list", "comma_expression", "comma_expression_opt",
  "statement", "labelled_statement", "compound_statement",
  "statement_decl_list", "statement_decl", "statement_list_nodecl",
  "expression_statement", "selection_statement", "elif_clause",
  "conditional_declaration", "case_value", "case_value_list", "case_label",
  "case_label_list", "case_clause", "switch_clause_list_opt",
  "switch_clause_list", "iteration_statement",
  "for_control_expression_list", "for_control_expression", "enum_key",
  "updown", "updownS", "updownEq", "jump_statement", "with_statement",
  "mutex_statement", "when_clause", "when_clause_opt",
  "cast_expression_list", "timeout", "wor", "waitfor",
  "wor_waitfor_clause", "waitfor_statement", "wand", "waituntil",
  "waituntil_clause", "wand_waituntil_clause", "wor_waituntil_clause",
  "waituntil_statement", "corun_statement", "cofor_statement",
  "exception_statement", "handler_clause", "handler_predicate_opt",
  "handler_key", "finally_clause", "exception_declaration",
  "enable_disable_statement", "enable_disable_key", "asm_statement",
  "asm_volatile_opt", "asm_operands_opt", "asm_operands_list",
  "asm_operand", "asm_clobbers_list_opt", "asm_label_list",
  "declaration_list_opt", "declaration_list", "KR_parameter_list_opt",
  "KR_parameter_list", "local_label_declaration_opt",
  "local_label_declaration_list", "local_label_list", "declaration",
  "static_assert", "cfa_declaration", "cfa_variable_declaration",
  "cfa_variable_specifier", "cfa_function_declaration",
  "cfa_function_specifier", "cfa_function_return",
  "cfa_typedef_declaration", "typedef_declaration", "typedef_expression",
  "c_declaration", "declaring_list", "general_function_declarator",
  "declaration_specifier", "invalid_types", "declaration_specifier_nobody",
  "type_specifier", "type_specifier_nobody", "type_qualifier_list_opt",
  "type_qualifier_list", "type_qualifier", "type_qualifier_name", "forall",
  "declaration_qualifier_list", "storage_class_list", "storage_class",
  "basic_type_name", "basic_type_name_type", "vtable_opt", "vtable",
  "default_opt", "basic_declaration_specifier", "basic_type_specifier",
  "direct_type", "indirect_type", "sue_declaration_specifier",
  "sue_type_specifier", "$@1", "sue_declaration_specifier_nobody",
  "sue_type_specifier_nobody", "type_declaration_specifier",
  "type_type_specifier", "type_name", "typegen_name", "elaborated_type",
  "elaborated_type_nobody", "aggregate_type", "$@2", "$@3", "$@4", "$@5",
  "type_parameters_opt", "aggregate_type_nobody", "aggregate_key",
  "aggregate_data", "aggregate_control", "field_declaration_list_opt",
  "field_declaration", "field_declaring_list_opt", "field_declaring_list",
  "field_declarator", "field_abstract_list_opt", "field_abstract",
  "cfa_field_declaring_list", "cfa_field_abstract_list",
  "bit_subrange_size_opt", "bit_subrange_size", "enum_type", "$@6", "$@7",
  "enumerator_type", "hide_opt", "enum_type_nobody", "enumerator_list",
  "visible_hide_opt", "enumerator_value_opt",
  "parameter_list_ellipsis_opt", "parameter_list",
  "cfa_parameter_list_ellipsis_opt", "cfa_parameter_list",
  "cfa_abstract_parameter_list", "parameter_declaration",
  "abstract_parameter_declaration", "cfa_parameter_declaration",
  "cfa_abstract_parameter_declaration", "identifier_list",
  "type_no_function", "type", "initializer_opt", "initializer",
  "initializer_list_opt", "designation", "designator_list", "designator",
  "type_parameter_list", "type_initializer_opt", "type_parameter", "$@8",
  "$@9", "new_type_class", "type_class", "assertion_list_opt",
  "assertion_list", "assertion", "type_list", "type_declaring_list",
  "type_declarator", "type_declarator_name", "trait_specifier",
  "trait_declaration_list", "trait_declaration",
  "cfa_trait_declaring_list", "trait_declaring_list", "translation_unit",
  "top_definition_list", "external_definition_list_opt",
  "external_definition_list", "up", "down", "external_definition", "$@10",
  "$@11", "$@12", "$@13", "$@14", "external_function_definition",
  "with_clause_opt", "function_definition", "declarator", "subrange",
  "asm_name_opt", "attribute_list_opt", "attribute_list", "attribute",
  "attribute_name_list", "attribute_name", "attr_name", "paren_identifier",
  "variable_declarator", "variable_ptr", "variable_array",
  "variable_function", "function_declarator", "function_no_ptr",
  "function_ptr", "function_array", "KR_function_declarator",
  "KR_function_no_ptr", "KR_function_ptr", "KR_function_array",
  "paren_type", "variable_type_redeclarator", "variable_type_ptr",
  "variable_type_array", "variable_type_function",
  "function_type_redeclarator", "function_type_no_ptr",
  "function_type_ptr", "function_type_array",
  "identifier_parameter_declarator", "identifier_parameter_ptr",
  "identifier_parameter_array", "identifier_parameter_function",
  "type_parameter_redeclarator", "typedef_name", "type_parameter_ptr",
  "type_parameter_array", "type_parameter_function", "abstract_declarator",
  "abstract_ptr", "abstract_array", "abstract_function", "array_dimension",
  "array_type_list", "upupeq", "multi_array_dimension",
  "abstract_parameter_declarator_opt", "abstract_parameter_declarator",
  "abstract_parameter_ptr", "abstract_parameter_array",
  "abstract_parameter_function", "array_parameter_dimension",
  "array_parameter_1st_dimension", "variable_abstract_declarator",
  "variable_abstract_ptr", "variable_abstract_array",
  "variable_abstract_function",
  "cfa_identifier_parameter_declarator_tuple",
  "cfa_identifier_parameter_declarator_no_tuple",
  "cfa_identifier_parameter_ptr", "cfa_identifier_parameter_array",
  "cfa_array_parameter_1st_dimension", "cfa_abstract_declarator_tuple",
  "cfa_abstract_declarator_no_tuple", "cfa_abstract_ptr",
  "cfa_abstract_array", "cfa_abstract_tuple", "cfa_abstract_function",
  "comma_opt", "default_initializer_opt", YY_NULLPTR
};

static const char *
yysymbol_name (yysymbol_kind_t yysymbol)
{
  return yytname[yysymbol];
}
#endif

#define YYPACT_NINF (-1924)

#define yypact_value_is_default(Yyn) \
  ((Yyn) == YYPACT_NINF)

#define YYTABLE_NINF (-1168)

#define yytable_value_is_error(Yyn) \
  0

/* YYPACT[STATE-NUM] -- Index in YYTABLE of the portion describing
   STATE-NUM.  */
static const int yypact[] =
{
      87,   -10, -1924,  3030,   197,   104, -1924,   546, -1924,  2323,
   -1924, -1924, -1924, -1924, -1924, -1924, -1924, -1924, -1924, -1924,
   -1924, -1924, -1924, -1924, -1924, -1924,   397, -1924,    58, -1924,
   -1924, 12585, -1924,  3030,   599, -1924,  3030, 12006, 12585,    56,
    2517,   224, -1924, -1924, -1924, -1924, -1924, -1924, -1924, -1924,
   -1924, -1924, -1924, -1924,   203,  1044,   211, -1924, -1924, -1924,
   -1924, -1924, -1924, -1924, -1924, -1924, -1924, -1924, -1924, -1924,
   -1924, -1924, -1924, -1924, -1924, -1924, -1924, -1924, -1924, -1924,
   -1924, -1924, -1924, -1924, -1924, -1924, -1924, -1924, -1924, -1924,
     243,   366, -1924, -1924, -1924, -1924, -1924, -1924,  5855,  5855,
   12585,   275,   373, 33376, -1924,   385, -1924, -1924,  3958, -1924,
     802, 16535, -1924, -1924,  3249, -1924, -1924, -1924, 19722, -1924,
     314,   394,   425,    88,    78, -1924,  5357,   528,   579,   607,
     527,  6122,   731,   897, 14131,   546, -1924,   712, 20064,  1925,
     546, -1924, -1924, -1924,  4637,   803, 30150, 12763,  1734,  4637,
    1324,   647, -1924, -1924, -1924, -1924,   546, -1924, -1924, -1924,
   -1924,   653, -1924, -1924, -1924, -1924,   673,    56,   546, -1924,
     546, 23487, -1924, -1924, -1924, 27537,  5855, -1924, -1924,  5855,
     705, -1924, -1924, 32720,   697, 32799,   759,   761, 32878, -1924,
   -1924,   788, 33432, -1924, -1924, -1924, -1924, -1924, -1924, -1924,
   32957, 32957, 23825, 30266,  6432, -1924, -1924, -1924, -1924,  3249,
     627, -1924,   658,   778, -1924,  1679,  5799, 33036, 32878, 32878,
   -1924,   799,   609,   794,   944,   559,   954,   784,   808,   805,
     874,     7, -1924,   849,   847, -1924, -1924, -1924,   869, -1924,
     875, -1924,   865, 27598,   892,  4855, -1924, -1924, -1924, -1924,
      86, 21721,   546,  3217, -1924, -1924,   882, -1924,   896,   924,
   -1924,   973, 32878, -1924, -1924, -1924, -1924, -1924, -1924, -1924,
   -1924, 23998,  4107,  3958,   459,   935,   937,   940,   947,   957,
     963, -1924, -1924,   546, 15443, 26180,   970, 24344,  1008, -1924,
    5550,  5211,   991, 22433, 21604,  4637,  4637,  1024,  4637,   126,
    4637,  1185,   869, -1924, -1924,   546, -1924,   988,  1049, -1924,
   -1924, -1924, -1924, 27767,  5855, -1924, -1924, 27828,  5619, -1924,
   -1924, 16717,   982, -1924, 20406, -1924,   955,  1324, 19893, -1924,
   -1924, 27997, -1924, -1924,  1018, -1924, -1924, -1924,  1017, -1924,
   30345,  1181, 30582, -1924,  1026,  5855,    56,  1042,  1060, -1924,
     546,   546,  3249, -1924, -1924, -1924,  5179,  6524,  1059,  1134,
     894,  1134, -1924,   546,   546,    60, 23255,   910,  1134, -1924,
     546,   546,    60,   546, -1924,   546, -1924,  4664, -1924, -1924,
    1079,  1091,  1324, 21782, 21899, 19722, -1924,  5357,   546,  4637,
   -1924,  2075,   647,  1086,  1172, 23255,  5855, -1924,  5855,    88,
   -1924, 14699, -1924,   955,  1324,  1094,  1172, 23255,  5855,   546,
   -1924, 10597, -1924, -1924, -1924, -1924,   955, -1924, -1924, -1924,
   -1924,  1324, -1924,  1270,  1138,  3619,  5855, -1924, 25682, -1924,
   -1924, -1924,  2517,    56, 23371,  1090,  7229, 25621, 21782, 17627,
   26570, -1924, 29204, -1924,  5855,  1134,    16,  1115, 24171, -1924,
    6432, 24690, -1924, 28058, 26570, -1924, -1924, 32878, -1924, -1924,
   -1924, -1924, -1924, -1924, 24690, -1924, -1924, 27077, 28058, 28058,
   15625,  1703,  1782, 24517,   641,  1907, -1924,   771,  1124,  1063,
   29204,  1085,  1130, -1924, -1924,  1136,  1162,  1168, 30661,  1179,
    1170, 32878,  3249, 32878,  3249, -1924, -1924,  3141, -1924, -1924,
   12006,  4340, 30740, 12006,  3249, -1924, -1924, -1924, -1924, -1924,
   -1924, -1924, -1924, -1924, -1924, -1924,  1194, 32878, -1924, -1924,
   24863, -1924, -1924, -1924, 32878, 32878, 32878, 32878, 32878, 32878,
   32878, 32878, 32878, 32878, 32878, 32878, 32878, 32878, 32878, 32878,
   32878, 32878, 32878, 30819, -1924, 12006,  4633, -1924, -1924,  1288,
   32878, -1924, -1924,  7229, 29254, -1924,  1215,  1228, -1924, -1924,
   -1924, -1924,  5855,  3807,   475,   826, -1924,  5855,   896, -1924,
    1182, -1924, 16899, 26739,   980, 22433, -1924,   955,  1324,  1233,
   -1924,  1018,  3780,    39,   770, -1924,   574,   647,  1232,   546,
    4855,  1253,   896,  4855,  1252, -1924,   831, -1924, 15807, -1924,
   -1924, -1924,   839, 26570, -1924,  5416,  3958,  1254,  1273,  1294,
    1305,  1308,  1313, -1924, -1924,   929,  1314, -1924,   859,  1314,
    5017, 25842,  1263, 17809, 25036,  1320, 33115,  1329, -1924, 29416,
   27997, -1924, -1924, 15989, -1924, 28227, -1924,   955,   955, 29798,
   -1924, -1924,  1018, -1924, -1924, -1924, 14510, 30898,  1482, 32878,
    4187,   974,  1317, -1924,   546,   546,  1317,   996, -1924,   546,
     546,  1341,  1317, -1924,   546,   546, -1924,  1314, -1924, 30977,
   17081, 28288, -1924, -1924,  5855, 26509,   955,   955, -1924, -1924,
    5017, -1924, 22611, -1924, 22611, -1924, 29042, -1924, -1924,  1317,
   17991, -1924, 27767, -1924, -1924, -1924,    50, 27138, 22789, -1924,
   -1924, -1924, -1924, -1924, 30100, -1924, -1924, 33194, -1924, 25391,
    4095, 30266, 30345,  1353,  1355, -1924, -1924,  1342, 30582,   441,
   -1924, -1924, -1924, 24517,  1368, -1924,   973, -1924,  3249,  7229,
    1347,  5179,   740,  1380,  1382,  1396,   879,  1402,  1407,  1409,
    1415,  1432,  1436,  6930,  5179, -1924, -1924, -1924,   546,  1371,
   29459, -1924, -1924,  1341,    88, -1924, -1924,    56,  1172, 26020,
   -1924, -1924,    88, -1924, -1924,    56, -1924, -1924,  5941,  6603,
    4664, -1924,  1010, -1924, -1924, -1924, -1924, 24517, 24517, -1924,
     955,   546,  7229, 17263,  3894, -1924, -1924, -1924, -1924, -1924,
   -1924, -1924,    56,  1172,  1456,  1453, -1924, -1924,  4637,  1458,
    1172, 23255, -1924, -1924,    56,  1172, -1924, -1924, 14181, -1924,
   -1924,   955,   955, -1924, -1924, -1924,   156,   815,   156,   647,
    1471, -1924, -1924, -1924, 26509,  1441,  1476, -1924, -1924,   858,
   26358, 21782, -1924,  1459, -1924, -1924, -1924, 28466,  1492,  1507,
    1284, 29949, 28520,  5855,  1134, -1924, -1924, -1924, -1924,  1484,
   26908,  1501,  1516,  1524, 17445,  1529,  1537,  1558,  1565, 32878,
    1567,  1571,  1584, 28582, 32878, -1924, -1924,  1940, -1924, -1924,
   -1924, 32878, -1924, 21187,  2407, -1924, -1924,   546,   546, -1924,
    1601,  1610, 30424, 30740,  1608, -1924, 30503, 12006, 32878,  1612,
   -1924,  1615, -1924, -1924,  4217, -1924,  1620, -1924,  4217, -1924,
   -1924, -1924, -1924,  1330,  1624, -1924, 30345, -1924,  1632,  1633,
   -1924,   799,   799,   799,   609,   609,   794,   794,   944,   944,
     944,   944,   559,   559,   954,   784,   808,   805,   874, 32878,
    1236, -1924,  4217, -1924,  5855, 13363,  1728, -1924, -1924, 22611,
    1134, 12585, -1924,  5855,  1634, 19553,  1641, -1924, -1924, -1924,
   -1924, -1924,  4855, -1924, -1924,  1738, 27307, 21365,  1801,  2810,
   -1924, -1924,   546,  1649,   546, -1924,   171,  1644,   950, 26570,
     993,  1636, -1924,   973, -1924, 24517, -1924, -1924, -1924,  1012,
    1314, -1924,  1020,  1314, 26020, -1924, -1924,  1341, 26020, -1924,
    1341, -1924, 21543, -1924, 27767, -1924, -1924, 16171,  1658, 25209,
    1660,   869,  1662, 18173, -1924, -1924, -1924, -1924, -1924, -1924,
   21604, 21543, 14510,  1666,   899,  1667,  1668,  1669,  1671,  1672,
    1674,  1675, -1924,  1373,  5099, -1924,  3295, -1924,  6081, -1924,
   -1924, -1924, 26020, -1924, -1924, -1924, -1924, -1924, -1924, 26020,
   -1924, -1924, -1924, -1924, -1924, -1924, -1924,  1341, -1924,  1676,
   27828, 17809, -1924, -1924, -1924,  1317,   955, -1924,  1350, -1924,
   -1924, -1924, -1924, -1924, -1924, -1924, 21543, -1924,  5855,  4217,
   -1924,  1680,   305,  1688,  1342, -1924, 30345,  1695, -1924,  1916,
   32878, -1924, -1924,  1033, -1924,  1694, 21543, -1924, -1924, 32878,
    1043,  1696,  1698,  1699,  1048,  1701,  1706,  1707,  1708,  1709,
    1711,  1045,  1314, -1924, -1924,  1159,  1314, -1924, -1924,  1173,
    1314, -1924, -1924, -1924, -1924, -1924, -1924,  7229,  1862,  1314,
     407, -1924,   869,  1370, -1924, -1924,    56,  1714, -1924, -1924,
    5941,  1005,  4664,  5941, -1924, 26020,  1051,  1715,  1064,  1716,
   -1924,  1320,   548, -1924,    56, 18708, -1924,    56,  1172,   548,
   -1924,    56, -1924, -1924, -1924, -1924, -1924,   756, -1924,  3249,
   -1924, -1924, -1924, -1924, -1924, 22789,  1134, -1924, 21543,    -7,
    1718, -1924, 26509,    -7,  3249, -1924, 27368,    -7, -1924, 32878,
   32878, 32878, -1924, -1924, -1924, -1924,  1719,  1722,  1725,  1726,
    2864, -1924,   919, -1924, -1924, -1924, 32878, 32878,  1731, 30345,
   -1924,  1730, -1924, -1924,  1730,  1735, -1924, -1924, -1924, -1924,
    3936, -1924,  3312, -1924,  1418, -1924,    -5, -1924,  1435, -1924,
   31056, -1924,  1342,    -7, -1924, -1924, 32878,  1443, -1924,   163,
   -1924, 13171, -1924, 13555,  5855,  1736, -1924,   548,  1741,   896,
   -1924, -1924, -1924,  7229, 28751, 18877, -1924,   310,   339, 24517,
    1720, -1924,  1720, -1924, -1924,   546,  2934, -1924,   171,  1644,
    1644,    86, -1924, -1924,  1752,  5855,  1762, -1924, -1924,  1763,
   -1924,  1771, -1924, -1924, 26020, -1924, -1924,  1341, 26020, -1924,
    1341,  1777,  1780, -1924,  1788,  1786,  1787, -1924, -1924, -1924,
   -1924, -1924, -1924,  1790, 21543, 21543, -1924,  1795, -1924,  1237,
    1314, -1924,  1246,  1381,  1314, -1924,   955,  8689,  3648, -1924,
     546,   546, -1924, -1924, -1924,  4980,  1950,  6897, -1924, -1924,
    1806,  1807, -1924, -1924, -1924, 22611, -1924,    88,  1472, 32878,
   -1924, 32878, -1924,  1804, -1924, 30582, -1924,   546, 21543,   546,
   -1924, -1924,  1383,  1314, -1924,  1393,  1314, -1924, -1924,  1416,
    1314, 26020, -1924, -1924,  1341, 26020, -1924, -1924,  1341, 26020,
   -1924, -1924,  1341,  1134, -1924,  1341, -1924, 31135, -1924, 32878,
   -1924, 29625, -1924, -1924,  1068, -1924, -1924, -1924, -1924, -1924,
     585, -1924, -1924, -1924, 19046,   548, -1924,    56, -1924, -1924,
    1805,  1808,  1809,   737, -1924, 26509, -1924, -1924, -1924, -1924,
    1227,  1813,  1811,  1076, -1924,  1812, -1924, -1924, -1924, -1924,
    1498,  1314, -1924, -1924, -1924, -1924, -1924, 30345,  1342, 31056,
    1817,  1818, -1924,  1864,  4217, -1924,  1864, -1924,  1864, -1924,
    4217,  4590,  4885, -1924, -1924, -1924,  1832, -1924, -1924,  5855,
   -1924, -1924, -1924,   739,   400, 15261,  1833,  1834, 23063,  1837,
    1838,  3526,  3562,  4367, 31214,  1841,  3107,  1842,  1845, 23063,
    1846, -1924, -1924,    56, 32878, 32878,  1987,  1843,   518, -1924,
   23652, 16353,  1844,  1849,  1823, -1924, -1924, -1924, -1924, -1924,
   -1924, -1924, -1924, -1924, -1924,  1561,   356, -1924,   157, -1924,
     356, -1924, -1924, -1924, -1924, -1924,  3249, -1924, -1924, 14321,
   20235, -1924,   392, -1924, -1924,  5855, -1924, -1924, -1924, -1924,
    5855, -1924,  7229, -1924,  1125, 26570,   896,   896,  1644,  1752,
    1848,  1850,   647,   134,  1853,  1825,   171, 19215, -1924,  1860,
    1872, -1924, -1924, -1924, 22077, 22255, -1924, -1924, -1924,  1876,
     546, 26020, -1924, -1924,  1341, 26020, -1924, -1924, 26020, -1924,
   -1924,  1341, 32878, 32878,  1874,  1877, -1924,  1879, -1924, -1924,
    4980,  3411,  7701,  6081, -1924, -1924, -1924,  1882, -1924, -1924,
    1880, -1924, -1924, -1924, -1924, -1924, -1924,  1886, 26020, -1924,
   -1924,  1341, 26020, -1924, -1924,  1341, 26020, -1924, -1924,  1341,
    1887,  1892,  1893,    88, -1924,  1490, -1924,     5, -1924,   869,
    1900, -1924, 12585, -1924, -1924, -1924,  1901, -1924, -1924, -1924,
    1902, 20947, -1924, -1924,  1899,  1903, -1924, -1924, 32878, -1924,
   27368, 32878, 26020, -1924, -1924,  1341,  1342,  1904, -1924, -1924,
   -1924,  1495,  1864, -1924,  4217, -1924,  4217, -1924, -1924, -1924,
   12006,   149,   336, -1924, -1924, -1924, -1924, 15261, 32878,  1915,
    1989, 15078, 13747, -1924,  1884, -1924,  1894, 32878,  1896, 30345,
    1897, 32878,  1908, -1924,  1911, 24517, 32878, -1924, 13939,  1226,
   -1924,  1912,    15, -1924,    11,  1995,   153,   546, -1924,  1928,
    1929, 23063, 23063, -1924, -1924,  2006, -1924, -1924,    -9,    -9,
     482, 14888, -1924,  1939,   475, -1924, -1924, -1924, -1924, -1924,
   -1924,  1931,  1942,   171,   171,    86,  5855,   546, 31293, -1924,
    1752, -1924, 19384, -1924, -1924, -1924,  1936, -1924,  1941,  1946,
   -1924,  1947,  1948,  1949, -1924, -1924,  1951, -1924,  1952, -1924,
   -1924,  1953,   546,  1957,  1959,  1960, -1924, -1924, -1924, -1924,
   -1924, 32878, -1924, 12585, -1924,  1955, -1924,   748,   790,   977,
   24517,   546,   546, 21782,   546, 28058,  1927,   435,   469,  2796,
   11734, -1924,   492,  5855,   546, -1924, -1924, -1924, -1924,  1961,
    1968, -1924, -1924,  1500,  1515,  1967, -1924, -1924, -1924, -1924,
    1849,  1978, 32878,   394,  1975,   527, 21126, 27598,  1189,  1982,
   23063,  1983, -1924, -1924, -1924, -1924,  1547, 23063, 32878,  2214,
     561, -1924, 32878, 30182, -1924, -1924,   530, -1924,  1342, -1924,
    1202, -1924, -1924,  1208,  1209,   663, -1924, -1924, -1924, -1924,
      56,  1226,  1986, -1924, -1924, 32878, -1924,  1988,   973, -1924,
   11865, 32878, 32878, -1924, -1924,   142,    -9, -1924,   440, -1924,
   -1924, -1924,  1720,   171,   546,  1752,  1752,   647,  1825, -1924,
   30345, -1924,  1990, -1924,   546,   546, -1924, -1924, -1924,  1985,
    1991, -1924, -1924, -1924, -1924, -1924, -1924, -1924, -1924, -1924,
   -1924, -1924,  1902,  1902,  1902,  1251, -1924,  5693, 28058,  5693,
     535, -1924, -1924, -1924,  6206, 32878,  7143,   176, -1924, -1924,
   -1924,   428,  1984,  1984,  1984,  5855, -1924, -1924, -1924, -1924,
   -1924, -1924, -1924, 23063, 23063,  1849, 22967,   102, 31372,  2081,
   23063, -1924, 32878, -1924, 31451,  2082,  1974, 25438, 31530, 23063,
   13939,  1849,  1442,  2678,  1976, 32878, -1924,  2001,   199, 23063,
   -1924, 23063, -1924,  2002, -1924, 28812,  1994,   973,   670, -1924,
   -1924,  2007,  1526,  1268, 23063,  2008, 23063, 23063, 23063,   896,
    1752, -1924,  2011,  2012, -1924,  1342,   546, -1924, -1924, -1924,
   -1924, -1924,   546,   546,   546, -1924,   569,  1481,  1999,   617,
   -1924,   619, -1924,  6206,   684, -1924,  7785,  6206, -1924,   546,
   -1924, -1924, -1924, -1924, -1924, -1924, -1924,    43,  5510,    98,
   18358, -1924, 12914, -1924,    28,  1280, 23063,  2099,   623,  1997,
     135, 23063, 32878,  1442,  2678,  2000, 31614,   846,   955,  1998,
     190,  2102, -1924, 31693, -1924, -1924, -1924, -1924, 31772, 32878,
   32878,  1849,  2003, 18539, -1924, -1924, -1924, 28812,  2004,  6809,
   28981,  3249, -1924,  2023,  2014,   119, -1924, 32878, 12006, -1924,
   -1924, 32878,   356, -1924, -1924, -1924,  2033,   546,   546,  2037,
   -1924, -1924, -1924, -1924, -1924,  1481,  2929,   624, -1924, -1924,
   -1924, -1924,   546,   546, -1924, -1924, -1924, -1924,  2036,  5693,
   23063,  2044, -1924, -1924,   -52, -1924,    76, -1924, -1924, -1924,
    2038,   477, -1924, -1924, 23063, -1924,    32, -1924, 23063, 32878,
    2046, 31851, -1924, -1924, 31930, 32009, 32878, 32878,  5017,  1849,
   -1924,   869, 32088, 32167, 23063,  2032,   344,  2034,   431,  1849,
   -1924, -1924,  2050,   477,  2004, 32878,  2054,  4870,  5815, -1924,
   -1924, -1924,  2045, -1924,  2112,  2060,   674,  2055, -1924, -1924,
    2063,  1295,   114,   546, -1924, -1924, -1924,  2064,  2066,  2067,
    2943, -1924, -1924,   546, -1924, -1924, -1924, -1924, -1924, 15261,
   32878, -1924, 32878, -1924, -1924,  1628, 20596, 20775, -1924, 23063,
   -1924, -1924,  1849, -1924, -1924,  1849,  2057,   457,  2058,   494,
    1849, -1924, -1924,   647, -1924,  1849, -1924,  1849, -1924,  2070,
   32246, 32325, 32404, -1924,  1628,  2073, -1924,    56,  3381,  5941,
     119,  2071, 32878,  2052,   119,   119, -1924, -1924, 23063,  2166,
   -1924,  1566,  1314, -1924, -1924,  1481,  2078, -1924, -1924,  1190,
    2085,  1628, -1924, -1924, -1924,  2080, 32483, 32562, 32641, -1924,
   -1924,  1849, -1924,  1849, -1924,  1849,  2086,    56, -1924,  2079,
     973,  2090, -1924,   682, -1924, -1924, 23063, 26020, -1924, -1924,
    1341, -1924, 23063, 10411, 23063, -1924,  1190, -1924, -1924,  1849,
   -1924,  1849, -1924,  1849, -1924, -1924,   973,  2087, -1924,  2069,
     973, -1924,  2093,    43, -1924, 23063, -1924, 12245, -1924,  1555,
   32878, -1924,  1296, -1924, -1924, -1924,   973,  5855,  2095,  2076,
   -1924, -1924,  1315, -1924, -1924,  2077,  5855, -1924, -1924
};

/* YYDEFACT[STATE-NUM] -- Default reduction number in state STATE-NUM.
   Performed when YYTABLE does not specify something else to do.  Zero
   means the default is an error.  */
static const yytype_int16 yydefact[] =
{
     886,     0,   893,   896,     0,   886,     3,   887,   888,   896,
     901,   900,    19,    24,    25,    11,    12,    13,    14,    15,
      16,    17,    18,    20,    23,   899,     0,   894,   897,     1,
       3,     0,   889,   896,     0,   892,   896,   163,     0,   862,
     886,   528,   529,   530,   531,   532,   533,   534,   535,   536,
     517,   519,   518,   520,     0,     0,     0,   538,   540,   567,
     541,   568,   544,   545,   565,   566,   539,   563,   564,   542,
     543,   546,   547,   548,   549,   550,   551,   552,   553,   554,
     555,   556,   557,   558,   559,   560,   561,   562,   569,   570,
     886,   572,   646,   647,   650,   652,   648,   654,     0,     0,
       0,     0,     0,    19,   617,   623,   840,   109,     0,    22,
       0,   512,   108,   107,     0,   861,    21,   902,   512,   841,
       0,     0,   450,   760,   452,   464,   884,   451,   486,   487,
       0,     0,     0,     0,   600,   886,   516,   521,   512,   523,
     886,   585,   537,   571,   496,   577,   886,   498,   595,   497,
     886,   614,   620,   599,   626,   638,   886,   643,   644,   627,
     697,   453,   454,     4,   848,   864,     0,     0,   886,   926,
     886,   512,   944,   945,   946,   512,     0,  1145,  1146,     0,
       0,   891,   895,     0,     0,     0,     0,     0,     0,   105,
     106,     0,    29,    31,     6,    10,    27,     7,     8,     9,
       0,     0,   512,     0,     0,   110,   111,   112,   113,   167,
      87,    30,    88,    26,    48,    86,   114,     0,     0,     0,
     129,   131,   135,   138,   141,   146,   149,   151,   153,   155,
     157,   159,   170,     0,   164,   165,   169,    32,     0,     4,
       3,   863,     0,   512,   851,     0,   649,   651,   653,   655,
       0,   512,   886,   700,   645,   573,   814,   809,   799,     0,
     849,     0,     0,   528,   842,   846,   847,   843,   521,   844,
     845,   512,     0,     0,     0,     0,     0,     0,     0,     0,
       0,   618,   621,   886,   512,   512,   107,   512,     0,   745,
       0,  1168,     0,   513,   512,   523,   503,   577,   504,   603,
     505,   886,   614,   607,   628,   886,   629,     0,     0,   741,
     746,   731,   735,   512,   747,  1113,  1114,   512,   748,   750,
     903,   512,     0,  1147,   600,   506,   507,   886,   512,   933,
     952,   512,  1152,  1144,  1142,  1150,   447,   446,     0,   178,
     766,   177,     0,   455,     0,     0,     0,     0,     0,   462,
     886,   886,     0,   445,  1025,  1026,     0,     0,   485,   884,
     886,   884,   906,   886,   886,   495,   512,   886,   884,   966,
     886,   886,   494,   886,   986,   886,   963,     0,   593,   594,
       0,     0,   512,   512,   512,   512,   465,   884,   886,   524,
     586,     0,   615,     0,   867,   512,     0,   514,     0,   760,
     466,   600,   578,   596,   886,     0,   867,   512,     0,   886,
     526,   886,   587,   588,   582,   499,   597,   501,   502,   500,
     602,   886,   616,   610,     0,   630,     0,   832,   512,   865,
     925,   927,   886,     0,   512,     0,     0,   600,   512,   512,
     512,  1156,   600,  1159,     0,   884,   884,     0,   512,    94,
       0,   512,   103,   512,   512,   114,    89,     0,    38,    42,
      43,    39,    40,    41,   512,    92,    93,   512,   512,   512,
     512,   110,   111,   512,     0,     0,   199,     0,     0,   753,
     600,   644,     0,   755,  1142,  1166,     0,     0,     0,     0,
       0,     0,     0,     0,     0,    28,    60,     0,    66,    67,
     163,     0,     0,   163,     0,   179,   180,   181,   182,   183,
     184,   185,   186,   187,   188,   189,   177,     0,   175,   176,
     512,    97,    90,    91,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   898,     0,     0,   833,   221,   439,
       0,   475,   476,     0,   600,   838,     0,     0,   795,   797,
     796,   798,     0,     0,   791,     0,   780,     0,   789,   801,
       0,   698,   512,   512,  1168,   513,   577,   603,   886,     0,
     747,   748,   700,   617,   623,   701,   702,   703,     0,   886,
       0,   812,   800,     0,     0,   162,     0,   624,   512,   806,
     756,   805,     0,   512,   758,     0,     0,     0,     0,     0,
       0,     0,     0,   904,   931,   886,   942,   950,   955,   961,
       0,   512,     0,   513,   512,   617,     0,     0,  1154,   600,
     512,  1157,  1066,   512,  1116,   513,   509,   510,   511,   512,
    1121,  1110,  1111,  1119,  1065,     2,   512,     2,   108,     0,
     886,   886,  1168,  1006,   886,   886,  1168,   886,  1022,   886,
     886,  1089,  1168,  1071,   886,   886,  1080,  1087,   739,     0,
     512,   512,   608,  1115,   749,   513,   604,   605,   609,   610,
       0,   473,   512,  1160,   512,  1131,   513,  1137,  1132,  1168,
     512,  1125,   512,  1134,  1126,     2,  1168,   512,   512,   935,
     954,  1143,   508,  1148,   600,   934,   953,     0,     2,    29,
       0,     0,   766,    30,     0,   764,   767,  1166,     0,     0,
     773,   762,   761,   512,     0,   869,     0,     2,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   909,   969,   993,   886,   491,
       0,   905,   914,  1056,   760,   907,   908,     0,   867,   512,
     965,   974,   760,   967,   968,     0,   985,   987,     0,     0,
       0,   481,   886,   879,   881,   880,   882,   512,   512,   584,
     513,   583,     0,   512,     0,  1149,  1153,  1151,   463,   515,
     601,   838,     0,   867,     0,     0,   456,   467,   525,     0,
     867,   512,   611,   838,     0,   867,   810,   527,   580,   581,
     579,   598,   613,   612,   619,   622,   617,   623,   641,   642,
       0,   811,   715,   751,   513,     0,   716,   718,   720,     0,
     512,   512,   866,     0,   437,   495,   494,   600,   107,     0,
       0,   512,   512,     0,   884,   458,     2,   459,   890,     0,
     512,     0,     0,     0,   512,     0,     0,     0,     0,     0,
       0,     0,     0,   512,     0,   128,   127,     0,   124,   123,
      33,     0,    34,   512,   886,   754,  1035,   886,   886,  1044,
       0,     0,     0,  1167,     0,   190,     0,   163,     0,     0,
      56,     0,    57,    64,     0,    63,     0,    59,     0,    58,
      62,   196,   195,     0,     0,    55,   766,   171,     0,     0,
     130,   132,   133,   134,   136,   137,   139,   140,   144,   145,
     142,   143,   147,   148,   150,   152,   154,   156,   158,     0,
       0,   166,     0,    35,     0,     0,   440,   483,   478,   512,
     884,     0,   838,     0,     0,     0,     0,   794,   792,   793,
     786,   522,     0,   784,   802,   575,   512,   512,   108,   886,
     749,   699,   886,     0,   886,   691,   700,   700,     0,   512,
       0,     0,   449,     0,   625,   512,   757,   759,   932,   886,
     943,   951,   956,   962,   512,   936,   938,   940,   512,   957,
     959,   702,   512,  1123,   512,  1133,  1124,   512,   107,   512,
       0,   615,     0,   513,     2,     2,  1155,  1158,  1112,  1117,
     513,   512,   512,     0,     0,     0,     0,     0,     0,     0,
       0,     0,  1090,     0,   886,  1169,  1076,  1075,   887,  1009,
    1027,  1077,   512,  1004,  1013,   737,  1007,  1008,   738,   512,
    1020,  1031,  1023,  1024,   740,  1073,  1074,  1088,  1161,     0,
     512,   513,  1118,  1122,  1120,  1168,   606,   641,     0,   733,
     732,   736,   742,  1129,  1136,  1130,   512,   743,     0,     0,
     775,   162,     0,     0,  1166,   772,  1167,     0,   768,     0,
       0,   771,   774,     0,     2,     0,   512,   477,   479,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,   886,   919,   923,   964,   886,   979,   983,   991,   886,
    1002,   911,   971,   995,   910,   970,   994,     0,     0,  1051,
       0,  1057,  1058,     0,   489,   870,     0,     0,   490,   871,
       0,     0,     0,     0,   482,   512,     0,     0,     0,     0,
     480,     0,   886,   872,     0,     0,   838,     0,   867,   886,
     873,     0,   634,   636,   632,   656,   928,   886,   947,     0,
     719,   721,   438,  1068,  1067,   512,   884,   460,   512,    95,
       0,    99,   512,   104,     0,   102,   512,     0,   118,     0,
       0,     0,   122,   126,   125,   200,     0,     0,     0,     0,
    1039,  1038,   887,  1040,  1036,  1037,     0,     0,     0,   766,
     115,  1166,   192,   191,  1166,     0,   168,    50,    51,    84,
       0,    84,     0,    84,     0,    71,    73,    53,     0,    49,
       0,    52,  1166,    98,   100,   161,     0,     0,   443,     0,
     230,     0,   223,   512,     0,     0,   839,   886,     0,   799,
     829,   824,   825,     0,   513,     0,   820,     0,     0,   512,
     782,   781,   782,   576,   574,   886,  1076,   694,   700,   700,
     700,     0,   710,   709,  1166,     0,     0,   815,   813,     0,
     850,     0,   808,   807,   512,   937,   939,   941,   512,   958,
     960,     0,     0,   725,     0,   726,   727,  1127,  1135,  1128,
    1138,  1139,  1140,     0,   512,   512,     5,     0,  1084,   886,
    1016,  1019,   886,   886,  1083,  1086,   512,     5,     0,  1072,
     886,   886,  1011,  1029,  1078,     0,   108,     0,  1010,  1028,
       0,     0,  1162,   744,   474,   512,     5,   760,     0,     0,
     776,     0,   777,     0,   769,     0,   763,   886,   512,   886,
       5,   484,   886,   920,   924,   886,   980,   984,   992,   886,
    1003,   512,   912,   915,   917,   512,   972,   975,   977,   512,
     996,   998,  1000,   884,   492,  1052,  1064,     0,  1063,     0,
    1055,     0,   875,   988,     0,   590,   589,   592,   591,   839,
     886,     3,   876,   817,     0,   886,   874,     0,   839,   877,
       0,     0,     0,   886,   717,   512,   752,   461,     5,    96,
    1069,     0,     0,     0,    44,     0,   119,   121,   120,  1048,
     886,  1047,  1050,  1042,  1041,   116,   117,   766,  1166,  1167,
       0,     0,    70,    80,     0,    74,    81,    84,    82,    65,
       0,     0,     0,    61,   198,   197,     0,   160,    36,     0,
     441,   222,   224,     0,     0,   512,     0,     0,   364,     0,
       0,     0,     0,     0,   201,     0,     0,     0,     0,   364,
       0,   412,   411,     0,   173,   173,   418,   617,   623,   218,
     512,   512,     0,   202,     0,   229,   203,   204,   205,   206,
     207,   208,   209,   210,   365,     0,   379,   211,   385,   387,
     390,   212,   213,   214,   215,   216,     0,   217,   225,   600,
     512,   227,     0,   852,   839,     0,   788,   827,   804,   821,
       0,   822,     0,   823,     0,   512,   799,   799,   700,  1166,
       0,     0,   706,   700,     0,   711,   700,     0,   448,     0,
       0,   929,   948,  1163,   512,   512,  1141,     5,     5,     0,
     886,   512,  1012,  1014,  1015,   512,  1030,  1032,   512,  1079,
    1081,  1082,     0,     0,   107,     0,     5,     0,  1005,  1021,
       0,     0,     0,     0,  1017,  1033,   734,     0,   457,   779,
       0,   883,   765,   770,   868,     5,   885,     0,   512,   913,
     916,   918,   512,   973,   976,   978,   512,   997,   999,  1001,
       0,     0,     0,   760,  1053,     0,  1059,     0,  1060,  1061,
       0,     3,     0,   819,   839,   878,     0,   656,   656,   656,
     639,   512,   722,   723,     0,     0,  1070,   101,     0,    37,
     512,     0,   512,  1043,  1045,  1046,  1166,     0,   194,   193,
      85,     0,    83,    72,     0,    78,     0,    76,   172,   444,
     163,     0,     0,   352,   353,   226,   228,   512,     0,     0,
       0,   512,   512,   348,     0,   346,     0,     0,     0,   766,
       0,     0,     0,   343,     0,   512,     0,   391,   512,     0,
     174,     0,     0,   419,     0,     0,     0,   886,   234,     0,
       0,   364,   364,   370,   369,   364,   381,   380,   364,   364,
       0,   600,   442,     0,   791,   826,   828,   803,   783,   787,
     785,     0,     0,   700,   700,     0,     0,   886,     0,   705,
    1166,   816,     0,   930,   949,   729,   728,   730,     0,     0,
    1165,     0,     0,     0,     5,     5,     0,  1092,     0,  1164,
     778,     0,   886,     0,     0,     0,   921,   981,   989,   493,
    1054,     0,   856,     0,     4,     0,   858,   886,   886,   886,
     512,   886,   886,   512,   886,   512,     0,     0,     0,   670,
     600,   657,     0,     0,   886,    54,    47,    45,    46,     0,
       0,    68,    75,     0,     0,     0,   356,   357,   354,   355,
     246,     0,     0,   248,   452,   247,   600,   512,     0,     0,
     364,     0,   331,   333,   332,   334,     0,   364,   201,   286,
       0,   279,     0,   201,   349,   347,     0,   341,  1166,   350,
       0,   345,   344,     0,     0,     0,   400,   401,   402,   403,
       0,   393,     0,   394,   358,     0,   359,     0,     0,   384,
       0,     0,     0,   373,   383,     0,   364,   386,     0,   388,
     410,   854,   782,   700,   886,  1166,  1166,   708,   711,   689,
     766,   712,     0,   818,   886,   886,  1018,  1034,  1085,     0,
       0,  1091,  1093,   468,   472,   922,   982,   990,  1062,     4,
     836,   860,   639,   639,   639,     0,   631,   670,   512,   670,
       0,   669,   668,   664,     0,     0,     0,     0,   671,   672,
     674,   886,   686,   686,   686,     0,   665,   682,   471,  1049,
      69,    79,    77,   364,   364,   249,   600,     0,     0,   267,
     364,   335,     0,   336,     0,   275,     0,   201,     0,   364,
     512,   287,     0,   313,     0,     0,   342,     0,     0,   364,
     363,   364,   404,     0,   395,   512,     0,     0,     0,   220,
     219,   366,     0,     0,   364,     0,   364,   364,   364,   799,
    1166,   690,     0,     0,   707,  1166,   886,   470,   469,  1094,
    1095,   837,   886,   886,   886,   640,     0,   678,   644,     0,
     684,     0,   666,     0,     0,   688,     0,     0,   659,   886,
     658,   675,   687,   676,   677,   683,   362,   235,     0,     0,
       0,   260,   364,   237,     0,     0,   364,   269,   284,   295,
     289,   364,   201,     0,   299,     0,     0,     0,   326,   290,
     288,   277,   280,     0,   337,   338,   339,   340,     0,     0,
     201,   314,     0,     0,   240,   361,   392,   512,   398,   405,
     513,   409,   360,     0,     0,   420,   371,     0,   163,   382,
     375,     0,   376,   374,   389,   790,     0,   886,   886,     0,
     693,   635,   637,   633,   661,     0,   886,     0,   679,  1104,
     681,  1096,   886,   886,   663,   685,   667,   660,     0,     0,
     364,     0,   236,   255,   250,   253,     0,   252,   259,   258,
       0,   886,   262,   261,   364,   271,     0,   268,   364,     0,
       0,     0,   276,   281,     0,     0,     0,   201,     0,   300,
     327,   328,     0,     0,   364,     0,   316,   317,   315,   318,
     283,   351,     0,   886,   398,     0,     0,     0,   886,   406,
     407,   408,     0,   413,     0,     0,     0,   421,   422,   367,
       0,     0,     0,   886,   696,   692,   713,     0,     0,     0,
    1100,  1099,  1101,   886,   662,  1097,  1098,   673,   245,   512,
       0,   257,     0,   256,   239,   263,   512,   512,   272,   364,
     273,   270,   285,   298,   296,   292,   304,   302,   303,   301,
     305,   282,   329,   330,   297,   293,   294,   291,   278,     0,
       0,     0,     0,   242,   263,     0,   399,     0,  1100,   887,
     420,     0,     0,     0,   420,     0,   372,   368,   364,     0,
     695,   886,  1107,  1109,  1102,     0,     0,   251,   254,   886,
       0,   264,   434,   433,   274,     0,     0,     0,     0,   325,
     323,   320,   324,   321,   322,   319,     0,     0,   396,     0,
       0,     0,   414,     0,   423,   377,   364,   512,  1103,  1105,
    1106,   680,   364,     0,   364,   238,   886,   312,   310,   307,
     311,   308,   309,   306,   241,   397,   426,     0,   424,     0,
     426,   378,     0,   243,   233,   364,   231,     0,   427,     0,
       0,   415,     0,  1108,   244,   232,     0,     0,     0,     0,
     428,   429,     0,   425,   416,     0,     0,   417,   430
};

/* YYPGOTO[NTERM-NUM].  */
static const yytype_int16 yypgoto[] =
{
   -1924,  -132,   -19,  -232,    59, -1924,    -3,   901,  1477,    22,
    -214, -1924,  -141, -1924,   637, -1924,  -849, -1103, -1924, -1110,
    3165, -1924,  7005, -1924,   178, -1924,  1803,   905,  1225,  1234,
     789,  1230,  1737,  1739,  1745,  1748,  1744, -1924,   187,   -70,
    -427, -1924,  1746, 10833,   825, -1924,  2084, -1924, -1924,  -756,
    9193, -1229,  2615, -1924,   132, -1924,  1062,    49, -1924, -1924,
      33, -1629,   146, -1924, -1911, -1658,   376,   121, -1924, -1924,
     638,   390, -1924, -1440, -1261,   307, -1924, -1924, -1924,   180,
   -1154, -1924, -1924, -1474,   479, -1924, -1924, -1924, -1924, -1924,
      82, -1380, -1924, -1924, -1924, -1924, -1924,   202,   496,   500,
     297, -1924, -1924, -1924, -1924,  -691, -1924,   130,    66, -1924,
     216, -1924,  -295, -1924, -1924, -1924,  1097,  -929,   721, -1594,
   -1924,   -12, -1388,   361,  6850,   722,   723, -1924,  -166, -1924,
   -1924,    37, -1924,   587,  2227,  1796,  -374,  4255,  7406,  -436,
      75,    47,   247,  2329,  2567, -1924, -1924,  2244, -1924,   560,
    5088, -1924,  2191, -1924,   600, -1924, -1924,  4454,   883,  5830,
    3157,   -60,  1956,  -139, -1924, -1924, -1924, -1924, -1924,  -302,
    9312,  9103, -1924,  -198,    13, -1924,  -989, -1924,   273, -1924,
     141,   589, -1924,  -115,  -252, -1924, -1924, -1924, -1924,  -174,
    9955, -1194,   827,   503,  1188, -1924,  -820,  -291,   139,  2451,
     551,  -650,  -222,   852,   244,  -418,  -383,  -324,  -711,  1279,
   -1924,  1639,   306, -1231,  1410, -1924, -1924,   667, -1924, -1222,
    -126,   -81,  -704, -1924,    -2, -1924, -1924, -1084, -1191, -1924,
   -1924, -1924, -1924, -1080, -1924,  -729, -1290,   -14, -1924, -1924,
   -1924, -1924, -1924, -1924,  -256, -1149,  -493, -1896,    79,  1909,
    5320,     2,   484,  2330, -1924,  4153,   415,  -354,  -341,  -329,
      34,   -95,   -94,   -85,   269,   -66,   -65,   -63,  -316,   550,
    -315,  -310,  -305,   625,  -297,  -286,  -276,  -281,  -643,  -580,
    -555,  -271,  -145,  -529, -1924, -1924,  -807,  1494,  1497,  1505,
    2843, -1924,   768,  8121, -1924,  -598,  -553,  -485,  -484,  -613,
   -1924, -1799, -1923, -1902, -1878,  -589,  1617,   -69,  -267, -1924,
     -62,   207,  -127, -1924, 11226,  2204,   -84,  -507
};

/* YYDEFGOTO[NTERM-NUM].  */
static const yytype_int16 yydefgoto[] =
{
       0,  1011,    31,   427,   338,   210,   211,   116,   117,  1472,
     212,   213,   214,  1403,  1404,   215,  1214,  1215,  1216,  1423,
     216,   217,   218,   219,   220,   474,   475,   221,   222,   223,
     224,   225,   226,   227,   228,   229,   230,   231,   232,  1072,
     233,   234,   235,   476,  1671,   517,   342,   519,   237,   903,
    1473,  1474,  1475,  1476,  1477,  1231,  1232,  2243,  1478,  1479,
    2072,  1781,  2075,  2076,  1991,  1992,  1993,  2210,  2211,  1480,
    1800,  1801,  2100,  1913,  1914,  2019,  1481,  1482,  1483,  1484,
    1485,  1942,  1946,  1689,  1681,  1486,  1487,  1688,  1682,  1488,
    1489,  1490,  1491,  1492,  1493,  1494,  1821,  2116,  1822,  1823,
    2028,  1495,  1496,  1497,  1674,  2126,  2127,  2128,  2269,  2282,
    2155,  2156,   433,   434,   935,   936,  1229,   119,   120,   121,
     122,   123,   124,   289,   322,   127,   128,   129,   130,   358,
     359,   436,   415,   291,   479,   292,   133,   480,   135,   136,
     268,   294,   295,   140,   141,   142,   254,   143,  1254,   296,
     325,   146,   382,   147,   326,   391,   298,   577,   300,   327,
     238,   152,   153,   303,   154,   820,  1392,  1390,  1391,  1751,
     304,   305,   157,   158,  1393,  1761,  1887,  1888,  1889,  2057,
    2058,  1762,  1969,  1981,  1890,   159,  1260,  1518,   252,  1263,
     306,  1264,  1265,  1709,  1013,   826,  1284,   307,   308,   827,
     310,   311,   312,   829,   600,   601,   343,   716,   717,   718,
     719,   720,   565,  1516,   566,  1252,  1250,   950,   567,   591,
     592,   569,   602,   161,   257,   258,   162,  1245,  1246,  1247,
    1248,     4,     5,  1379,  1380,   941,  1503,   163,   555,   556,
     393,   405,   799,   164,   346,   165,   771,  1073,   788,  1381,
       7,     8,    26,    27,    28,   166,   773,   362,   363,   364,
     774,   168,   169,   170,   171,   172,   173,   174,   367,   775,
     369,   370,   371,   776,   373,   374,   375,  1029,   653,   654,
     655,  1030,   376,   658,   659,   660,   875,   876,   877,   878,
     752,  1123,  1369,   313,  1615,   662,   663,   664,   665,   666,
     667,  2060,  2061,  2062,  2063,   640,   314,   315,   316,   317,
     483,   333,   177,   178,   179,   319,   884,   668
};

/* YYTABLE[YYPACT[STATE-NUM]] -- What to do in state STATE-NUM.  If
   positive, shift that token.  If negative, reduce the rule whose
   number is the opposite.  If YYTABLE_NINF, syntax error.  */
static const yytype_int16 yytable[] =
{
      23,  1074,   733,  1015,   481,   435,    23,   547,   779,    32,
     652,    38,  1685,   275,   276,   734,   796,  1506,   722,  1083,
     656,  1517,  1791,   277,   239,    25,   673,   735,    23,   579,
      23,    25,  1059,    23,  1060,    23,   856,    23,  1034,   869,
     736,   737,   278,   279,  1041,   280,   738,   594,   443,  1218,
     282,   739,  1031,  1783,  1509,    25,   332,  1783,    25,   740,
     938,  1384,  1142,   489,  1519,   167,  1016,  1193,   131,  1388,
     741,   758,   167,   896,  1149,   131,   904,  2151,   138,   588,
     742,  2083,  1053,  1227,  1501,   138,   260,  -830,  1458,  1600,
    1676,  1017,  2077,  1019,  2150,    23,    23,    23,  1606,  2078,
     793,  1426,  1827,  1428,  -831,    23,   137,  1425,   589,   757,
    2084,    23,   805,   137,  2159,    23,   765,  1018, -1025,   568,
     256,   259,  1825,    23,   347,  2070,   399,  1201,    23,  1431,
    1204,    23,  2137,  1331,   167,    23,  2071,   131,   792,    50,
      51,    52,    53,    54,  1705,  1035,   657,   138,   348,  1038,
     804,   542,   329,  2138,   672,  1044,   344,  1504,   631,     9,
    1836,  1020,  1021,  1198,  1366,   365,     1,  1432,   394, -1025,
    1199,   241,   406,    23,   344,   137,    23,  2139,   607,   608,
    1828,  1261,  1062,     1, -1025,   846,  1988,  1989,   609,  1067,
    1368,  1296,   596,  1509,  2137,  1222,  2198,    29,   445,   543,
     435,   446,   104,   105,   443,   349,    23,   610,   611,  1826,
     612,  1458,  1802,  1237,  1693,  2138, -1025,     2,   438,   846,
    1328,   549,  2085, -1025,  1944,  1660,  2160,    37,  1802,   435,
    2120,   551,     3,   240,     2,     1,  1088,  -867,   176,  2139,
    1679,   435,    23,   649,   687,   176,  1326,   196,   693,     3,
      23,  2152,  2153,   345,   339,  -867,  2077,  2142,   110,  1784,
    1945,   275,   276,  1784,  1784,   340,  1340,   564,   833,    23,
      23,   277,  -510,  1683,  2079,    32,  1686,  1134,   139,  1990,
    1784,   341,    23,  1988,  1989,   139,     2,    23,    23,  1140,
     278,   279,  2124,   280,  1699,  1700,  1646,  1684,  2083,   429,
    1687,     3, -1167,   900,  1498,  1604,   329,   176,   673,   852,
     871,    23,   348,  1262,  1745,    23,  1675,  1632,   585,  2142,
    2091,    23,     1,   786,  1829,    23,   240,  1633,  1635,  1637,
      32,   624,  1710,  -886,   478,  2083,   689,   713,  1439,  -704,
     696,  2204,    23,  1776,  1978,   176,  -704,   139,  1398,    23,
    1262,  1979,   244,    23,    23,   585,   673,  1440,   699,  1137,
    1139,  1031,   705,  1925,   815,   871,   456,   724,   673,  1015,
    1980,  1124,   245,     2,    23,  2103,  2023,  1091,   332,  1128,
     250,   389,    23,  1413,    23,  1414,    56,   330,     3,  2204,
    1092,   329,   125,    23,  1078,    23,   522,   523,    23,   125,
     366,  1034,  1093,   395,  1019,    23,   806,   407,   963,   348,
    1053,   332,   251,   438,   733,  1094,  1095,  1385,   794,   329,
     795,  1096,    23,    23,   821,    23,  1097,   734,  1314,    23,
     256,  1184,  1016,    23,  1098,   800,   672,   964,   749,   735,
     754,    23,   438,  1712,   261,  1099,   482,   762,   256,   595,
     176,  1329,   736,   737,   438,  1100,  1676,  1017,   738,  1019,
    1205,   125,  1061,   739,   568,   522,   844,   568,  1641,  1642,
     835,   740,  1020,  1021,  1537,  1538,  1683,  2006,   725,  1330,
    1802,   438,   741,  1297,   672,  1510,   815,   954,  1418,    23,
    1331,    23,   742,    34,    23,   386,   672,  2209,    23,   400,
    1684,    23,  1126,  1007,  1511,   657,  1148,     1,   336,  1845,
    1846,   954,  1085,   240,  1512,  1023,  1645,   180,  1575,   871,
    2206,  1509,  1948,   899,   845,   847,  2209,  1020,  1021,  2180,
    1778,  1835,  1784,  1513,  1675,  1838,   672,  1144,  1918,  1680,
     389,   330,   262,    23,  1147,  1514,   361,   672,  1323,  1151,
      23,  1268,   995,  2246,   271,  1783,     1,  1273,     2,    23,
      23,  -431,  -431,  1066,    23,   832,  1366,  1439,  2132,  1916,
     631,    35,    36,     3,  1924,  1631,  1068,   240,   840,    23,
     478,   644,  1367,   478,   944,   946,  1692,    23,   337,   953,
      23,   144,  1368,   700,  1643,  1086,   478,   706,   144,  1049,
      -5,   750,    23,    23,   552,    32,   871,     2,    32,   840,
     350,  1949,   564,  1079,  1080,   564,  2182,    23,    23,   624,
     478,   947,     3,  1064,  1363,     1,   330,     1,   428,  1882,
     613,   148,   871,  1077,  1081,   435,   607,   608,   148,   699,
     705,    32,  2216,    23,   351,  -431,   609,    23,   798,  1950,
     282,   522,   478,     1,   330,   948,   949,  1159,  1314,   240,
     144,  2013,  2018,  1883,     1,   610,   611,  1895,   612,   871,
     801,    23,  1015,   275,   276,  1566,     2,    23,     2,  2218,
     624,   368,  1675,   277,   389,   672,  1896,   271,  2005,  1547,
    1550,     3,   849,     3,   -25,   853,  1055,   855,   532,   533,
     148,  1285,   910,   350,     2,   871,  1626,    23,   858,   713,
    1895,   860,   861,   862,  1168,     2,  -834,   624,  1782,     3,
    1285,   353,  1782,  1803,  1926,    23,    23,  2045,    23,  1972,
       3,   144,  1919,    32,   377,  1016,   631,  1920,   403,  1803,
      23,    23,  2094,  2095,  1979,  1312,    32,  1318,   534,   535,
    1507,  -886,  1334,  -835,   351,  1313,   372,  1319,  -886,  1271,
    1017,  1784,   797,  2054,   908,    23,    23,    23,  1784,  1784,
     181,   148,   745,  2093,    36,  1285,  1091,   699,   705,    23,
     786,    23,   352,    32,   673,  1773,  1018,  1774,   398,  1092,
     525,  2110,  2065,  1266,  1979,  1285,   526,   527,   871,  2143,
     491,  1093,  1616,   329,   246,   492,  -506,   247,   248,   840,
     249,  2066,   864,  2067,  1094,  1095,     1,  2089,  2144,   424,
    1096,  1058,   389,   865,   866,  1097,   568,     1,   426,   840,
     624,   493,    32,  1098,  1931,     1,   494,   840,   574,  1920,
      23,  2034,   428,    32,  1099,  2193,  2035,   976,   438, -1026,
    2194,   361,    32,  2259,  1100,   613,   595,   750,  2260,    50,
      51,    52,    53,    54,   672,  1166,   450,     2,  2171,     1,
     389,   672,  1294,  1295,   700,   706,   447,  1285,     2,  1311,
      36,   657,     3,   657,  1059,  1060,     2,   995,  1966,  1125,
    1971,    23,  1387,     3,     1,    23,   968,  1129,  1071,   970,
   -1026,     3,  1394,   713,    24,  1610,   495,   746,  1640,   428,
      24,   613,   672,   750,   149, -1026,  1872,  1015,   281,   105,
       2,   149,   798,  1167,  1143,  1288,   144,  1236,   453,    23,
     454,    23,  1552,  1241,    24,     3,  1150,    24,    23,   271,
      23,   242,   870,  1061,  1568,     2,   871, -1026,  1808,    23,
     378,   379,  1338,   380, -1026,   144,  1228,   457,  1873,   381,
       3,  1813,   104,   105,   538,  1238,   148,   144,    50,    51,
      52,    53,    54,     1,   564,   167,   528,   529,   131,   828,
    1016,   995,   747,   149,   271,   524,   368,   539,   138,     1,
    1333,  1803,  -886,   840,   144,   148,   540,   951,     1,    24,
      24,   952,   972,  1285,  1285,  1017,   973,   148,     1,    23,
     974,  1573,   700,   706,   975,   320,   137,   541,   110,  1696,
     544,    23,   545,    23,     2,    23,   574,    24,   988,  1158,
      32,  1297,   750,  1159,   148,   607,   608,  1178,   403,     3,
       2,   546,  1182,   548,   624,   609,  1875,  1285,   759,     2,
    1104,   590,   750,     1,   149,     3,     1,   574,   550,     2,
    1200,   836,   107,   428,     3,    23,    23,   750,  1032,  -853,
     613,   389,   647,   713,     3,     1,    23,    24,  1235,   759,
      24,   530,   531,   750,   798,  1520,  1521,   563,   873,     1,
    1327,     1,   750,   593,  1170,   536,   537,  1698,   984,   112,
     113,   196,   750,  1061,     2,   672,   614,     2,   615,   246,
     490,   616,   247,   248,    23,   249,  1225,  1420,   617,     3,
    1421,  1267,     3,   107,     1,   952,     2,    23,   618,    23,
      23,  1286,    32,  1241,   619,    32,   840,   669,  1436,  1955,
       2,     3,     2,  1032,   632,  1874,    24,   647,   176,   957,
    1286,   645,   176,   647,   586,     3,    23,     3,  1111,  1114,
     958,   113,   681,   682,  1269,  1039,   699,   705,   952,   647,
    -509,    23,   657,   649,  1135,     2,   613,   522,   750,  1135,
    1524,  1274,   644,   750,   745,   750,   627,   695,   139,  1278,
       3,    24,   708,   750,    32,   723,   713,   828,    50,    51,
      52,    53,    54,   721,  1337,  1286,   107,    23,   975,    23,
    1739,   726,   428,  1775,  1351,    24,   750,   759,   750,    24,
    1782,   750,  1375,   683,   684,  1286,   871,  2212,  2213,   727,
     713,    23,   873,  1241,   748,  1377,   750,  1135,     1,   871,
      23,   750,   347,   112,   113,  1397,    24,  1619,   777,   149,
     798,  1620,     1,   730,   814,   105,  1228,   574,  1372,  1570,
     778,  1571,    23,   791,     1,   880,   881,   595,   344,     1,
     131,   803,   481,  -508,  1988,  1989,  1382,   574,   149,  1386,
    1500,  1312,  1318,  1389,   834,   574,   848,  1525,    24,     2,
     149,  1313,  1319,  1112,  1115,   872,  1697,    24,   389,    24,
     975,   882,   125,     2,     3,    23,  1242,  1286,   137,    24,
     828,   883,    23,  1061,    23,     2,     1,   149,     3,   746,
       2,   918,   919,   920,   921,     1,   818,    24,  1355,   823,
       3,  -511,   750,   242,  1627,     3,   885,    50,    51,    52,
      53,    54,  1359,   886,  1701,    24,   750,  1816,  1817,  1818,
    1819,  1820,   176,   955,   424,  1539,   887,  1406,  1407,  1408,
    1907,   144,  1602,   888,   871,   934,  1555,     2,  1113,  1116,
     107,   906,  1241,  1928,  1415,  1416,     2,   871,  1306,  1929,
    1930,  1161,     3,   975,   871,  1567,    50,    51,    52,    53,
      54,     3,   942,   890,   747,   892,   957,   943,   895,  1577,
     647,   148,    24,     1,   961,   905,  1541,   958,   113,   966,
     750,   871,  1226,  1437,   713,  1545,  1311,   657,   657,   647,
    1405,    23,  1965,   971,   828,   978,   975,    23,    23,    23,
     911,   912,   913,  1286,  1286,  1702,    23,   644,   886,  2039,
     176,   574,  1593,   871,   979,   713,   969,   933,    23,    23,
      23,  2086,   176,    23,     2,   871,   713,  1614,   683,  1165,
       1,  1639,     1,    24,    24,   980,  2197,  2279,    24,     3,
     871,  2276,     1,  1654,  1656,  1658,   981,  1286,  1664,   982,
     139,  1785,   131,   962,   983,  1785,  2285,   626,   399,  1004,
    2286,    24,  1500,    23,    24,     1,    23,    23,  1005,  2229,
    1024,   144,    23,  2233,  1219,  1220,  1242,    23,   828,    23,
     649,     2,  1870,     2,   707,  1241,   595,  1076,   595,  1605,
     137,   991,   627,     2,  1324,  1325,     3,  1694,     3,   -20,
     733,  1075,  1695,   394,   406,   828,  2119,  1084,     3,   828,
    1089,   148,  1770,   734,  1370,  1371,     2,  1111,  1114,  1763,
    1548,  1101,  1578,  1102,   647,   735,   750,    23,    23,    23,
      23,     3,  1582,   828,  1118,    32,   750,  1103,   736,   737,
    1962,  1963,  1964,  1105,   738,    24,  1644,     1,  1106,   739,
    1107,  1057,  1743,   828,   574,  1586,  1108,   740,  1744,   750,
     828,   176,  1429,  1430,   125,  1669,  1718,  1719,   741,    23,
    1792,  1793,   478,  1109,  1794,  1795,  1242,  1110,   742,  1433,
    1430,  2130,  1156,  1726,  1938,  1728,   825,  1438,  1430,  1091,
    1747,  1748,  1749,   456,   107,   846,  1852,  1911,     2,  1087,
    1145,    23,  1092,    23,  1731,  1146,   167,  1961,  1851,   131,
    1982,  1982,  1982,     3,  1093,     1,  1569,  1430,  1155,   138,
    2055,  1157,   176,  1162,   750,  1169,   713,  1094,  1095,  1679,
    1680,   112,   113,  1096,  1740,   871,  1163,  1622,  1097,  1772,
    1430,   750,  1171,  1716,  1901,  1430,  1098,   137,   713,   713,
    1968,  1164,  1112,  1115,   149,   627,   828,  1099,    23,  1902,
    1430,  1172,   139,  1763,  1787,  1173,     2,  1100,  1787,  1787,
    1241,  2037,  2038,    23,  1174,  1792,  1793,   176,  1175,  1794,
    1795,     3,  1988,  1989,   482,  1787,  -128,  -128,  -128,  -128,
    -128,  -128,   137,  2033,  1927,   800,   137,   137,  1848,  1869,
    2276,  2277,  1911,  1176,   176,  2237,  1177,  -507,  1179,   750,
      23,  1912,  1180,   137,    24,  1242,   389,    50,    51,    52,
      53,    54,   574,   914,   915,  1181,    23,  1113,  1116,  1400,
      23,  1952,  1953,   733,   916,   917,   922,   923,   395,   407,
    1837,  1839,  1196,  1777,  1779,   399,   734,   167,  1983,  1984,
     131,  1197,  1202,  1859,  1860,  1897,  1207,   713,   735,  1208,
     138,  1217,  1221,   144,   713,  -127,  -127,  -127,  -127,  -127,
    -127,   736,   737,  1223,  1224,  1234,   125,   738,  1239,   176,
    1249,   496,   739,   497,   498,   499,  1970,   714,   137,  1255,
     740,  2125,  1840,  1253,   149,   828,  1258,   713,   585,   828,
    1270,   741,  1290,   148,  1291,    24,  1292,  1298,  1299,  1300,
    1301,   742,  1302,  1303,    24,  1304,  1305,   713,   500,   139,
    1322,   501,   502,    24,   176,  -170,   503,   504,   176,   176,
     386,   400,  1332,  1336,  1405,  1339,  2046,  1342,   580,  1343,
    1344,  2049,  1345,  2031,    23,   176,    23,  1346,  1347,  1348,
    1349,    23,  1350,    23,  1364,  1373,  1376,  1378,  1242,  1399,
    1409,   672,    23,  1410,   139,   595,  1411,  1412,   139,   139,
     713,   713,   828,  1422,   641,  1419,   828,   713,  1417,     6,
     828,   684,  1505,  1515,    30,   139,   713,  1985,  2074,   176,
      50,    51,    52,    53,    54,   868,   713,  1523,   713,   263,
      42,    43,    44,    45,    46,    47,    48,    49,   798,  1526,
    1527,   713,  1528,   713,   713,   713,  1613,  1127,  1531,   243,
     176,  1532,  1932,    50,    51,    52,    53,    54,  1183,  1533,
     801,  1534,  1535,   125,  1536,  2031,  1540,  1787,  1561,    24,
      23,  2081,  1572,    23,    23,    32,  2125,  1564,  1565,    32,
    2125,  2125,  1607,  1785,  1617,  1608,  1609,  1618,  1621,   713,
     139,  1628,  1629,   713,   176,   137,  1630,   408,   713,   253,
    1638,  1673,  1647,  1648,  2113,   144,  1651,  1652,   125,  1941,
    1661,  1665,   125,   125,  1666,  1668,  2257,  1678,  1708,   -24,
    1677,  1707,   275,   276,   871,  1703,    23,  1704,    23,   125,
      12,  1713,   277,   389,    15,    16,    17,    18,    19,    20,
      21,    22,  2268,  1714,   397,   148,  2268,  1720,    -5,   410,
     613,  1727,   797,  1729,  1730,   414,   580,  1732,  1736,   423,
    1396,  1186,  2280,  1737,  1738,   425,    23,   713,  1742,  1746,
    1764,  1750,  1771,  1242,  1765,  1401,  1789,   430,  1804,   431,
    2207,   713,  2074,   634,  1640,   713,   109,   580,  1805,  1069,
    1807,  1809,   828,    55,  1680,    23,   828,  1831,  1832,   828,
     403,   713,  1811,  1458,   125,  1812,  1824,  1841,  1843,   685,
    1844,  1325,  1854,   691,    23,    23,   149,  1855,  1856,  1857,
    1858,  1881,  2231,  1871,  1863,  1861,  1862,   176,  1865,   828,
    1866,  1867,  1899,   828,    24,    24,  1900,   828,  1903,    90,
      91,    92,    93,    94,    95,    96,    97,   386,   400,  1904,
     345,  1908,   329,   798,  1910,  1935,   713,  1937,  1956,  1959,
    1885,   582,   144,  1996,  2001,  1960,    24,   139,  2002,  2022,
    2020,  2027,  1281,   828,  1892,   595,  1282,  2041,  2036,  2047,
    2048,  2088,  2090,  2102,  2104,    23,    23,  1070,  2032,   714,
     641,    32,   620,  2064,  2097,   713,  1787,  2111,  2115,  2122,
    2278,  2133,   148,  1787,  1787,  2136,  2154,   144,  2123,   750,
     679,   144,   144,  2149,   680,  2129,  2163,  2179,  2183,  2181,
    1320,  2190,   699,   705,   137,  2187,  2191,  1321,   144,  2192,
    2195,   137,   137,   713,  2196,  2201,   702,  2202,  2203,   713,
    2219,   713,  2215,  2217,  2227,  2230,  2232,   148,  2236,  2242,
    2247,   148,   148,  2245,  2254,  2256,  2270,  1767,   132,   728,
     729,  2258,   713,  2271,  2273,   132,  2283,   797,   148,   751,
    2284,  2287,   755,   756,    23,   924,   760,   867,   925,   763,
     764,   125,   766,    23,   767,   926,   928,   580,   641,   927,
    1672,   931,  1892,  1442,  1892,  2267,  2274,   789,  2208,  2281,
     518,   745,  2186,   144,  2024,  2226,  1815,   580,  2288,  1893,
    2012,  2096,  2199,   802,  1947,   580,  2185,  1933,   807,  2228,
     810,  1934,   335,   825,  2114,  2234,  2272,   132,   149,  2184,
     813,  1502,  1756,  1757,  1758,   255,    10,   595,   418,   595,
      24,   831,  2147,   148,  1880,   323,  2241,   790,  1690,    24,
    1706,  1954,    24,    24,    24,  1335,   176,    24,  1082,  2255,
      24,  1842,  1251,   176,   176,  1741,   182,  1187,     0,   634,
    1188,  1213,  1792,  1793,     0,  1213,  1794,  1795,  1189,   595,
       0,     0,     0,   714,  1894,     0,     0,   403,     0,   871,
       0,  1111,  1114,     0,     0,     0,   139,   823,   132,  1911,
       0,     0,   441,   139,   139,     0,    24,     0,  1917,  1213,
       0,    24,     0,     0,     0,     0,     0,   993,    11,     0,
      50,    51,    52,    53,    54,     0,     0,  1893,     0,  1893,
       0,     0,   269,     0,     0,  1009,   746,    12,     0,    13,
      14,    15,    16,    17,    18,    19,    20,    21,    22,     0,
       0,     0,     0,     0,     0,     0,     0,   595,     0,     0,
       0,     0,  1529,     0,     0,     0,  1530,  1052,   409,     0,
     553,   580,     0,   411,     0,   604,   416,     0,   421,     0,
     144,     0,     0,     0,  1892,   149,     1,   679,  1063,     0,
       0,   643,    33,     0,     0,   965,     0,     0,   967,     0,
       0,     0,  1894,     0,  1894,     0,     0,     0,     0,     0,
     125,   747,   628,     0,     0,     0,     0,   125,   125,     0,
     148,   462,     0,     0,   985,     0,  1112,  1115,     0,     0,
     149,     0,     0,   745,   149,   149,     0,     2,     0,  1590,
       0,     0,     0,  1591,     0,     0,  1213,  1592,     0,     0,
     107,   149,     3,   714,     0,   703,  1070,     0,   441,  1027,
    1033,     0,   309,  1036,  1037,     0,  1040,     0,  1042,  1043,
       0,     0,     0,  1045,  1046,     0,   873,     0,     0,     0,
     750,     0,    24,    24,     0,     0,     0,   112,   113,   787,
       0,     0,     0,   132,     0,     0,     1,     0,     0,     0,
       0,  1113,  1116,  1111,  1114,     0,     0,    24,     0,     0,
     782,     0,   785,     0,   580,     0,   641,     0,     0,  1893,
       0,     0,   132,     0,   409,   411,   149,   677,     0,   421,
       0,    12,     0,     0,   132,    15,    16,    17,    18,    19,
      20,    21,    22,     0,   335,     0,     0,     2,     0,     0,
       0,     0,   851,     0,     0,     0,     0,  1117,   604,     0,
       0,   132,     3,     0,    24,     0,     0,   323,   746,     0,
     270,     0,     0,     0,     0,     0,   714,   335,     0,     0,
       0,   751,     0,     0,     0,     0,     0,  1213,     0,  1427,
       0,    24,     0,     0,  1894,     0,     0,     0,    24,     0,
     323,   390,     0,     0,     0,     0,     0,     0,     0,   144,
       0,     0,     0,   413,   417,     0,   144,   144,   409,     0,
       0,     0,     0,     0,   909,  1152,  1153,  1154,     0,  1721,
       0,    24,     0,  1722,     0,   309,  1723,     0,  1112,  1115,
       0,  1243,     0,   747,     0,     0,     0,     0,     0,   148,
       0,     0,   993,     0,     0,     0,   148,   148,     0,   463,
       0,     0,     0,     0,     0,     0,  1733,     0,     0,     0,
    1734,     0,   309,     0,  1735,     0,     0,   643,     0,     0,
       0,     0,   580,  1191,     0,     0,  1194,  1195,   828,     0,
    1287,     0,     0,     0,     0,  1052,    24,     0,     0,   377,
       0,     0,     0,   149,    24,    24,     0,   977,     0,     0,
    1769,    24,     0,  1113,  1116,     0,     0,     0,     0,     0,
      24,     0,     0,    50,    51,    52,    53,    54,     0,     0,
      24,     0,    24,     0,     0,   309,  1792,  1793,  2014,  2015,
    1794,  1795,  2016,  2017,  1233,    24,   993,    24,    24,    24,
       0,     0,     0,   871,     0,     0,     0,  1006,     0,     0,
     390,     0,     0,  1911,     0,     0,     0,     0,  1027,     0,
       0,  1257,  -202,  1259,     0,  1054,     0,    50,    51,    52,
      53,    54,     0,     0,     0,     0,     0,     0,  1275,     1,
       0,   390,     0,    24,   714,     0,     0,    24,     0,     0,
       0,  1213,    24,     0,     0,     0,     0,  1213,  1213,  1213,
      12,     0,   354,   355,    15,    16,    17,    18,    19,    20,
      21,    22,     0,     0,   628,     0,     0,   604,     0,     0,
       0,     0,  2121,  1309,     0,     0,     0,     0,     0,   107,
       2,  1243,    50,    51,    52,    53,    54,    50,    51,    52,
      53,    54,     0,   107,     0,     3,    50,    51,    52,    53,
      54,     0,     0,     0,     0,  1884,   109,     0,   390,     0,
       0,    24,  1885,     0,     0,     0,   112,   113,     0,   957,
       0,   604,   604,   647,     0,    24,     0,     0,   114,    24,
     958,   113,     0,     0,     0,     0,     0,     0,     0,  2172,
       0,     0,     0,     0,   390,    24,     0,   107,     1,   390,
    1352,     0,     0,     0,  1356,     0,     0,     0,  1360,     0,
       0,     0,     0,   309,     0,     0,     0,     0,   132,     0,
       0,     0,   149,   873,     0,     0,     0,   750,   462,   149,
     149,  1243,     0,    10,   112,   113,   787,   390,     0,   309,
       0,     0,     0,     0,     0,     0,     0,     0,   553,     2,
      24,     0,     0,     0,     0,     0,  1395,     0,   703,   785,
       0,     0,   107,     0,     3,     0,     0,   107,     0,     0,
       0,     0,     0,     0,   309,     0,   107,     0,     0,     0,
     628,     0,     0,     0,     0,     0,     0,     0,  2055,    24,
       0,     0,   750,   957,     0,     0,     0,   647,     0,   112,
     113,  1213,  2055,  1213,   958,   113,   750,     0,     0,     0,
       0,   390,     0,   112,   113,    11,     0,   409,     0,     0,
       0,     0,     0,   309,     0,   309,   714,    24,     0,     0,
    1233,     0,   390,    24,    12,    24,    13,    14,    15,    16,
      17,    18,    19,    20,    21,    22,     0,     0,     0,     0,
       0,     0,     0,     0,  1309,     0,    24,     0,   132,     0,
       0,     0,     0,   604,     0,     0,     0,     0,    24,   604,
    1243,     0,     0,     0,     0,     0,     0,    24,   151,     0,
     390,     0,  1662,     0,     0,   151,   390,     0,     0,     0,
       0,     0,   390,  1054,     0,     0,     0,     0,  1542,     0,
     761,  1546,  1549,     0,     0,     0,     0,     0,     0,  1558,
    1559,    12,     0,    13,    14,    15,    16,    17,    18,    19,
      20,    21,    22,     0,   309,     0,     0,     0,     0,     0,
       0,     0,   390,     0,     0,     0,  1574,     0,  1576,     0,
       0,  1579,     0,   390,  1583,    12,     0,   151,  1587,    15,
      16,    17,    18,    19,    20,    21,    22,   893,   302,     0,
       0,   390,     0,     0,     0,   151,   463,     0,     0,     0,
       0,  1160,     0,     0,     0,     0,     0,     0,     0,  1601,
       0,   392,     0,     0,     0,   151,     0,     0,     0,     0,
       0,  1663,  1611,     0,     0,     0,     0,     0,    50,    51,
      52,    53,    54,     0,   894,     0,     0,  1121,     0,  1623,
       0,     0,   879,  1243,     0,     0,     0,   714,   151,     0,
       0,    12,   151,   583,   584,    15,    16,    17,    18,    19,
      20,    21,    22,     0,     0,     0,     0,     0,   449,     0,
     452,     0,     0,   455,     0,     0,     0,     0,     0,   302,
       0,     0,     0,    12,     0,   465,   466,    15,    16,    17,
      18,    19,    20,    21,    22,   390,     0,     0,     0,     0,
       0,     0,   521,   455,   455,     0,     0,     0,     0,   110,
     309,   390,     0,     0,    50,    51,    52,    53,    54,     0,
     151,   585,     0,     0,   390,     0,     0,   570,   151,    12,
     587,   354,   355,    15,    16,    17,    18,    19,    20,    21,
      22,     0,     0,     0,     0,  2262,    12,   455,   302,     0,
      15,    16,    17,    18,    19,    20,    21,    22,   107,     0,
       0,   302,   151,   309,   302,     0,     0,     0,     0,  1546,
     392,   151,   455,   604,     0,     0,     0,     0,   986,     0,
     132,   989,   309,     0,   646,   109,     0,     0,   647,     0,
     151,     0,     0,     0,   151,   648,   113,     0,   302,     0,
       0,   392,   109,     0,     0,   151,     0,   114,   151,     0,
       0,     0,     0,     0,     0,    12,     0,   354,   355,    15,
      16,    17,    18,    19,    20,    21,    22,     0,  1243,     0,
       0,     0,     0,     0,     0,     0,     0,   309,     0,     0,
       0,     0,     0,   151,   107,    12,     0,   354,   355,    15,
      16,    17,    18,    19,    20,    21,    22,   309,     0,     0,
     151,   151,   151,     0,     0,     0,     0,     0,     0,     0,
    2117,   109,   151,     0,   750,     0,     0,     0,   392,     0,
       0,   112,   113,     0,   151,     0,     0,     0,     0,     0,
     390,     0,     0,   114,     0,     0,     0,   390,     0,   761,
    1308,   109,   819,     0,     0,   151,  1830,     0,     0,     0,
       0,   151,     0,     0,   392,   151,   302,   151,     0,   392,
       0,     0,     0,   114,     0,   302,     0,     0,   302,     0,
     151,   151,     0,     0,     0,     0,  1849,     0,   390,   309,
       0,   302,     0,     0,   151,   151,   151,   302,     0,     0,
     302,     0,     0,     0,     0,     0,     0,   392,   455,     0,
      12,  1864,    13,    14,    15,    16,    17,    18,    19,    20,
      21,    22,     0,     0,     0,     0,  1611,  1611,  1611,     0,
    1876,   243,     0,  1878,     0,     0,     0,     0,     0,     0,
       0,     0,   132,  1898,     0,     0,    12,   302,    13,    14,
      15,    16,    17,    18,    19,    20,    21,    22,     0,   455,
     455,   455,   455,   455,   455,   455,   455,   455,   455,   455,
     455,   455,   455,   455,   455,   455,   455,   455,     0,     0,
       0,   392,     0,     0,     0,     0,   879,   879,     0,   604,
    1653,     0,     0,     0,     0,     0,     0,     0,     0,   302,
     151,  2029,   392,    12,     0,   816,   817,    15,    16,    17,
      18,    19,    20,    21,    22,   309,   309,     0,     0,     0,
       0,     0,     0,  1951,     0,   302,  1655,     0,     0,     0,
     151,     0,    12,  1957,  1958,     0,    15,    16,    17,    18,
      19,    20,    21,    22,     0,     0,   309,   587,   151,     0,
    1001,   302,     0,     0,     0,     0,   392,   151,     0,   309,
     302,   110,   392,     0,     0,     0,   151,     0,     0,     0,
     751,     0,     0,   151,     0,     0,     0,     0,     0,     0,
       0,   390,     0,     0,     0,     0,     0,  1308,   109,     0,
       0,     0,  1276,  2029,     0,  1279,     0,   302,   151,   132,
       0,     0,   392,     0,   455,     0,     0,   819,  1759,   151,
     114,   151,     0,   392,     0,     0,  1612,   302,     0,   151,
       0,     0,     0,     0,   151,   151,     0,     0,     0,     0,
       0,   392,     0,     0,     0,  2050,     0,     0,     0,   604,
       0,  2051,  2052,  2053,   132,     0,     0,     0,   132,   132,
     302,     0,     0,     0,     0,     0,     0,     0,  2069,     0,
       0,     0,     0,     0,    12,   132,   354,   355,    15,    16,
      17,    18,    19,    20,    21,    22,     0,  1122,     0,     0,
       0,     0,     0,     0,     0,     0,   151,     0,     0,     0,
       0,    12,   309,    13,    14,    15,    16,    17,    18,    19,
      20,    21,    22,     0,   302,   302,     0,   761,  1598,     0,
     302,     0,     0,     0,  1353,     0,     0,     0,  1357,     0,
       0,     0,  1361,     0,   604,     0,  2134,  2135,   151,     0,
       0,     0,     0,     0,   585,  2141,     0,     0,     0,     0,
     132,  2145,  2146,     0,     0,     0,     0,     0,     0,     0,
    1877,   392,  1879,     0,   945,   309,   309,   151,   151,     0,
    2157,     0,     0,     0,   392,     0,     0,     0,   151,   151,
       0,     0,     0,     0,     0,     0,     0,   151,    12,     0,
    1141,   302,    15,    16,    17,    18,    19,    20,    21,    22,
     151,     0,  2157,     0,   455,     0,     0,  2141,     0,   455,
     151,     0,     0,   879,     0,   879,     0,     1,     0,     0,
       0,     0,  2200,     0,     0,     0,     0,   455,     0,     0,
      12,     0,  2205,     0,    15,    16,    17,    18,    19,    20,
      21,    22,  1209,  1650,     0,     0,   390,  1210,     0,  1211,
       0,     0,    12,     0,  1667,     0,    15,    16,    17,    18,
      19,    20,    21,    22,     0,     0,     0,     0,     2,     0,
       0,     0,     0,     0,   455,     0,   151,     0,   151,     0,
       0,   107,   151,     3,     0,  1967,   109,     0,     0,  1424,
    2238,     0,     0,   151,   151,     0,  1212,     0,  2244,     0,
      50,    51,    52,    53,    54,     0,   151,   108,   109,     0,
       0,     0,   302,     0,     0,     0,     0,     0,   112,   113,
       0,   151,  1543,     0,     0,   151,     0,   132,     0,   151,
     114,   151,  2265,     0,   302,  2244,   302,     0,     0,     0,
    1001,     0,     0,     0,   455,     0,     0,   392,   151,   151,
       0,     0,     0,     0,     0,     0,  2265,     0,     0,     0,
       0,     0,     0,     0,     0,  1580,     1,     0,  1584,   151,
       0,     0,  1588,     0,     0,     0,   151,     0,     0,     0,
      50,    51,    52,    53,    54,     0,     0,   151,  1001,    12,
       0,   281,   105,    15,    16,    17,    18,    19,    20,    21,
      22,    12,     0,   151,     0,    15,    16,    17,    18,    19,
      20,    21,    22,     0,     0,     0,     0,     2,     0,     0,
       0,     0,     0,   151,     0,   455,     0,     0,     0,     0,
     107,     0,     3,  1624,     0,     0,     0,     0,   390,     0,
       0,   274,     0,     0,     0,   109,     1,     0,  1069,     0,
       0,     0,     0,     0,     0,     0,   108,   109,     0,     0,
       0,     0,     0,     0,   360,     0,   134,   112,   113,     0,
       0,     0,   151,   134,     0,     0,  1833,  1834,     0,   114,
       0,    12,   151,   354,   355,    15,    16,    17,    18,    19,
      20,    21,    22,     0,     0,     0,     0,     2,     0,     0,
       0,     0,   151,     0,     0,   151,     0,   390,     0,   151,
     107,    12,     3,   151,     0,    15,    16,    17,    18,    19,
      20,    21,    22,  1209,   455,   455,   455,     0,  1210,     0,
    1211,     0,     0,   390,     0,   134,   646,   109,    55,     0,
     647,   455,   455,     0,     0,     0,   293,   648,   113,     0,
       0,     0,     0,   324,     0,     0,   132,     0,     0,   114,
       0,     0,     0,   132,   132,     0,     0,   109,     0,     0,
     302,   455,     0,   401,     0,     0,     0,  1212,     0,     0,
       0,   392,   151,     0,     0,  1909,   302,     0,    94,    95,
      96,    97,  1915,     0,     0,     0,     0,     0,  1522,     0,
       0,     0,     0,     0,     0,     0,   437,     0,     0,     0,
     442,   151,     0,     0,     0,   151,     0,     0,     0,     0,
       0,     0,     0,     0,   651,  1940,     0,     0,     0,     0,
       0,   151,   151,     0,    12,     0,    13,    14,    15,    16,
      17,    18,    19,    20,    21,    22,   897,     0,     0,     0,
       0,     0,     0,   390,     0,     0,     0,     0,     0,     0,
       0,    12,   151,    13,    14,    15,    16,    17,    18,    19,
      20,    21,    22,     0,   455,   151,   455,     0,   554,     0,
       0,     0,     0,     0,     0,     0,   575,     0,   151,   732,
     360,     0,   151,   898,     0,     0,   151,     0,  1986,  1987,
       0,     0,     0,     0,     0,  1997,     0,   605,  1599,     0,
     772,     0,     0,     0,  2011,     0,     0,     0,     0,   623,
     629,   151,   635,     0,  2025,     0,  2026,     0,  1657,   675,
       0,     0,   151,     0,     0,     0,     0,     0,     0,  2040,
       0,  2042,  2043,  2044,     0,   299,     0,     0,   686,     0,
       0,     0,   686,     0,     0,     0,   293,     0,     0,     0,
       0,     0,     0,   704,     0,     0,   629,     0,     0,   772,
       0,     0,     0,     0,     0,     0,     0,   390,     0,     0,
       0,     0,   302,     0,     0,     0,     0,  2082,     0,     0,
     455,  2087,   743,     0,     0,     0,  2092,     0,     0,     0,
       0,   437,     0,     0,     0,     0,     0,   302,   302,     0,
       0,     0,   770,     0,     0,     0,     0,   780,   704,   293,
     324,   263,    42,    43,    44,    45,    46,    47,    48,    49,
     437,     0,     0,     0,     0,     0,   392,   151,     0,     0,
       0,     0,   437,     0,     0,     0,   808,     0,     0,     0,
       0,   811,   151,     0,     0,     0,   812,    50,    51,    52,
      53,    54,     0,   824,   151,  2148,     0,     0,     0,   437,
       0,   151,   151,   837,   575,     0,     0,     0,   151,  2158,
       0,     0,   151,  2161,    12,   151,   772,     0,    15,    16,
      17,    18,    19,    20,    21,    22,  1209,     0,     0,  2178,
       0,  1210,     0,  1211,     0,   575,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   151,     0,     0,   299,   151,
       0,   637,     0,   151,     0,     0,     0,    12,   676,   814,
     105,    15,    16,    17,    18,    19,    20,    21,    22,   151,
     109,     0,     0,  1634,     0,     0,     0,   637,   151,     0,
    1212,   637,     0,     0,  2214,   299,     0,   151,    12,   151,
     354,   355,    15,    16,    17,    18,    19,    20,    21,    22,
       0,     0,     0,     0,     0,     0,     0,     0,     0,  1014,
       0,     0,     0,   651,   302,     0,   932,   107,   302,   302,
    2059,     0,     0,  2235,     0,     0,     0,     0,     0,     0,
       0,     0,   302,     0,     0,   302,     0,   623,   635,     0,
       0,     0,     0,   768,   109,     0,     0,     0,   299,     0,
       0,     0,     0,     0,   112,   113,     0,     0,   392,     0,
       0,  2261,     0,   293,     0,     0,   114,  2263,     0,  2266,
       0,     0,  1847,     0,     0,     0,     0,     0,     0,   151,
       0,     0,  2059,   455,     0,     0,   686,     0,     0,  1003,
    2275,     0,   772,     0,  1090,   629,     0,     0,   623,     0,
       0,     0,     0,   299,  1010,     0,   360,   360,  2059,  2059,
     151,   824,     0,     0,     0,  1026,     0,   302,     0,     0,
     151,     0,   151,     0,     0,     0,     0,   392,     0,   557,
       0,  1131,   772,   772,   299,  1051,   635,   558,   559,   560,
     561,     0,  1056,     0,     0,   772,     0,   293,     0,   293,
       0,     0,     0,   392,   151,   575,     0,   686,     0,     1,
       0,     0,   629,   575,     0,     0,     0,     0,     0,     0,
    2059,  2059,     0,     0,     0,     0,     0,     0,     0,    12,
       0,    13,    14,    15,    16,    17,    18,    19,    20,    21,
      22,     0,     0,  2059,    12,     0,   354,   355,    15,    16,
      17,    18,    19,    20,    21,    22,   455,     0,     0,    12,
       2,     0,     0,    15,    16,    17,    18,    19,    20,    21,
      22,  1209,     0,   107,   824,     3,  1210,     0,  1211,     0,
       0,     0,     0,     0,  1132,     0,   299,   637,   562,     0,
       0,  2059,     0,     0,     0,   151,     0,     0,   623,  2117,
     109,     0,     0,   750,  2239,     0,   563,     0,  2059,     0,
     112,   113,   299,     0,     0,   109,   437,     0,  1636,     0,
       0,     0,   114,   392,     0,  1212,     0,     0,     0,     0,
       0,     0,     0,     0,   302,   637,     0,   302,   676,     0,
       0,     0,     0,     0,     0,   824,   704,   299,     0,     0,
       0,     0,   151,   637,    12,     0,   704,     0,    15,    16,
      17,    18,    19,    20,    21,    22,     0,     0,     0,   575,
       0,     0,     0,     0,     0,     0,     0,     0,   629,   145,
       0,     0,     0,   107,   299,   637,   145,     0,   824,  1190,
       0,    12,     0,   104,   105,    15,    16,    17,    18,    19,
      20,    21,    22,     0,   299,     0,   637,     0,     0,  1560,
     109,     0,   299,   455,     0,     0,     0,     0,     0,     0,
     112,   113,     0,  2101,   392,  1014,     0,     0,     0,     0,
       0,     0,   114,     0,     0,     0,     0,  1310,     1,   651,
       0,   651,     0,     0,   151,     0,     0,   392,   145,   110,
       0,     0,     0,     0,   293,     0,   134,     0,     0,   297,
    1244,     0,   455,     0,     0,     0,     0,     0,     0,     0,
       0,   686,   824,    12,  1256,   354,   355,    15,    16,    17,
      18,    19,    20,    21,    22,     0,   402,     0,     0,     2,
       0,     0,     0,     0,     0,     0,     0,   299,     0,   824,
       0,     0,     0,   824,     3,     0,     0,   293,     0,   686,
       0,     0,  1051,     0,   635,  2173,     0,     0,     1,   145,
       0,     0,     0,     0,     0,     0,   293,   824,  1308,   109,
     772,     0,     0,     0,     0,     0,     0,     0,  1307,     0,
     455,     0,     0,  1374,     0,   772,   772,   824,     0,     0,
       0,   114,     0,    12,   824,   354,   355,    15,    16,    17,
      18,    19,    20,    21,    22,   686,   302,     0,   299,     2,
       0,     0,     0,   151,   151,   455,     0,   455,     0,     0,
       0,   293,   107,     0,     3,    12,     0,   354,   355,    15,
      16,    17,    18,    19,    20,    21,    22,     0,     0,   576,
       0,   293,     0,     0,     0,     0,     0,     0,   356,   109,
       0,     0,     0,     0,   107,     0,     0,   455,     0,   112,
     113,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,   114,   297,     0,     0,   636,     0,     0,     0,     0,
     646,   109,   402,     0,   647,     0,     0,     0,     0,     0,
     824,   648,   113,     0,   151,     0,   772,     0,     0,   637,
    1244,   636,     0,   114,   649,   636,     0,     0,     0,   297,
     637,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     575,     0,     0,   293,     0,     0,     0,   824,   273,    50,
      51,    52,    53,    54,     0,   455,     0,     0,   328,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   637,     0,
       0,   299,     0,   637,   145,     0,     0,     0,     0,     0,
       0,  1557,     0,     0,     0,   347,     0,     0,  1014,     0,
     651,    12,   297,    13,    14,    15,    16,    17,    18,    19,
      20,    21,    22,   145,     0,     0,     0,     0,  1499,     0,
       0,     0,     0,     0,     0,   145,     0,     0,     0,   809,
    1244,     0,     0,     0,   637,     0,     0,     0,     0,     0,
       0,  2073,     0,     0,     0,     0,   576,     0,     0,     0,
       0,     0,   145,     0,     0,     0,   402,   297,     0,   824,
      12,     0,     0,   824,    15,    16,    17,    18,    19,    20,
      21,    22,     0,     0,     0,     0,     0,     0,     0,   293,
     293,     0,     0,     0,     0,     0,     0,     0,   297,   107,
       0,   780,     0,     0,     0,   183,     0,     0,   184,     0,
     185,   186,  1562,   187,     0,     0,     0,     0,     0,     0,
     293,     0,     0,     0,     0,   108,   109,     0,     0,     0,
     188,   603,   606,   293,     0,     0,   112,   113,     0,   637,
       0,     0,     0,     0,     0,     0,   824,   639,   114,     0,
     824,     0,     0,     0,   824,     0,     0,     0,     0,     0,
     189,   190,   191,     0,   192,   193,   104,   105,    15,    16,
      17,    18,    19,    20,    21,    22,   194,   195,   196,  1244,
       0,   197,   198,   199,     0,   200,   201,     0,     0,     0,
     824,     0,     0,   107,     0,     0,     0,     0,     0,     0,
     297,   636,     0,     0,    12,   772,    13,    14,    15,    16,
      17,    18,    19,    20,    21,    22,   731,   744,     0,   202,
       0,     0,   110,   203,     0,     0,   297,     0,     0,   204,
     112,   113,   205,   206,   207,   208,     0,     0,     0,   637,
    1499,     0,   781,     0,     0,   606,     0,     0,     0,   636,
       0,     0,   402,  1014,  1310,   651,   651,     0,     0,   645,
       0,   297,     0,     0,     0,     0,   293,   636,     0,     0,
       0,     0,     0,    12,   576,    13,    14,    15,    16,    17,
      18,    19,    20,    21,    22,     0,     0,     0,   830,     0,
       0,     0,     0,     0,     0,  1691,     0,     0,   297,   636,
     841,     0,     0,     0,     0,     0,     0,     0,   850,     0,
     576,     0,   576,     0,   603,     0,     0,     0,   297,     0,
     636,     0,  1244,     0,     0,     0,   297,     0,   695,   293,
     293,     0,     0,   841,     0,     0,   824,     0,     0,     0,
     824,     0,     0,   824,     0,     0,     0,    12,     0,   354,
     355,    15,    16,    17,    18,    19,    20,    21,    22,     0,
       0,     0,     0,     0,     0,     0,     0,     0,    50,    51,
      52,    53,    54,   824,     0,     0,   107,   824,   637,     0,
       0,   824,     0,     0,     0,     0,     0,   576,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   134,     0,     0,
       0,   150,  1884,   109,     0,     0,  1760,     0,   150,  1885,
       0,   297,     0,   112,   113,     0,     0,   824,     0,     0,
       0,     0,     0,     0,     0,   114,     0,     0,     0,   145,
       0,     0,     0,   639,     1,     0,     0,     0,     0,     0,
       0,     0,  1786,     0,     0,     0,  1786,  1786,     0,     0,
       0,     0,  1891,     0,     0,     0,     0,     0,   576,     0,
       0,     0,     0,  1786,     0,   299,     0,     0,     0,    12,
     150,   354,   355,    15,    16,    17,    18,    19,    20,    21,
      22,   301,   297,     0,     0,     2,   505,   506,   507,   508,
     509,   510,   511,   512,   513,   514,   515,     0,   107,     0,
       3,   576,     0,     0,     0,   339,   830,  1244,   404,    12,
    1028,    13,    14,    15,    16,    17,    18,    19,    20,    21,
      22,   637,     0,     0,  2117,   109,     0,     0,   750,     0,
       0,     0,   516,     0,     0,   112,   113,     0,   134,     0,
       0,   150,     0,     0,     0,     0,     0,   114,   704,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       1,     0,     0,     0,     0,     0,     0,   576,     0,   145,
    1891,     0,  1891,   636,     0,     0,     0,  1974,     0,  1891,
       0,     0,  1906,   603,   636,   576,     0,     0,     0,     0,
       0,     0,     0,     0,     0,    12,     0,   354,   355,    15,
      16,    17,    18,    19,    20,    21,    22,     0,     0,     0,
       0,     2,   576,     0,     0,     0,   576,     0,     0,   830,
     576,   578,   636,     0,   107,   297,     3,   636,  1130,  1133,
       0,     0,     0,     0,     0,     0,     0,   603,   603,   576,
     576,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     768,   109,     0,     0,   301,     0,     0,   638,     0,     0,
     576,   112,   113,     0,   404,     0,  2068,   576,     0,  1891,
    1891,     0,     0,   114,     0,     0,     0,     0,   636,     0,
       0,  1976,     0,   638,     0,     0,     0,   638,     0,     0,
       0,   301,     0,     0,   576,     0,     0,     0,     0,     0,
       1,     0,     0,     0,     0,     0,   637,     0,     0,     0,
       0,     0,  2007,     0,   576,  1786,     0,     0,     0,     0,
       0,     0,   772,     0,     0,     0,     0,     0,     0,     0,
    2030,     0,     0,   830,  1192,    12,   150,   354,   355,    15,
      16,    17,    18,    19,    20,    21,    22,     0,     0,     0,
       0,     2,     0,     0,   301,     0,     0,     0,     0,     0,
       0,     0,  1891,   576,   107,   150,     3,     0,     0,     0,
       0,     0,     0,   636,     0,     0,    12,   150,   354,   355,
      15,    16,    17,    18,    19,    20,    21,    22,     0,     0,
    1315,   109,     0,   576,     0,     0,   576,     0,   578,     0,
     576,  1316,   113,     0,   150,   107,     0,     0,   404,   301,
    1131,   772,     0,   114,     0,     0,     0,   830,     0,     0,
       0,     0,  2030,     0,     0,     1,     0,     0,     0,   603,
       0,   356,   109,     0,     0,   603,     0,     0,     0,     0,
     301,     0,   112,   113,   830,     0,     0,     0,   830,     0,
       0,  2140,     0,     0,   114,     0,     0,     0,     0,     0,
      12,   145,   354,   355,    15,    16,    17,    18,    19,    20,
      21,    22,   830,   636,     0,     0,     2,     0,     0,     0,
       0,   772,   772,     0,     0,     0,     0,     0,     0,   107,
       0,     3,   830,     0,     0,     0,     0,     0,     0,   830,
       0,     0,   576,     0,     0,     0,   576,     0,     0,     0,
       0,     0,     0,  2188,     0,  1884,   109,     0,     0,     0,
       0,     0,   576,   576,     0,     0,   112,   113,     0,   637,
       0,     0,     0,     0,     0,     0,     0,     0,   114,     0,
       0,     0,   301,   638,  1786,     0,     0,     0,     0,     0,
       0,  1786,  1786,   576,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,   576,     0,   301,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   576,
       0,     0,     0,   576,     0,     0,     0,   576,     0,     0,
       0,   638,     0,     0,   404,   830,     0,     0,     0,     0,
       0,     0,     0,   301,     0,     0,     0,     0,     0,   638,
       0,     0,   636,     0,     0,     0,   578,     0,     0,     0,
       0,   637,     0,   576,     0,     0,     0,     0,     0,     0,
       0,     0,   824,     0,     0,     0,     0,     0,     0,     0,
     301,   638,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   578,     0,   578,     0,     0,     0,     0,     0,
     301,     0,   638,     0,     0,     0,     0,     0,   301,     0,
       0,     0,     0,   145,     0,     0,     0,    50,    51,    52,
      53,    54,     0,     0,   191,     0,   192,   193,   104,   105,
      15,    16,    17,    18,    19,    20,    21,    22,     0,   297,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   603,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   402,   578,
       0,     0,     0,     0,   830,     0,     0,     0,   830,     0,
       0,   488,     0,     1,   110,   203,     0,     0,     0,     0,
       0,     0,     0,   301,     0,   636,    50,    51,    52,    53,
      54,     0,   576,   576,     0,     0,     0,     0,     0,   576,
       0,   150,     0,   576,     0,     0,   576,  1563,    12,     0,
     354,   355,    15,    16,    17,    18,    19,    20,    21,    22,
       0,     0,     0,     0,     2,     0,     0,     0,     0,     0,
     578,     0,     0,     0,     0,     0,   576,   107,     0,     3,
     576,   830,     0,     0,   576,   830,     0,     0,     0,   830,
       0,     0,     1,     0,   301,     0,     0,     0,     0,     0,
     145,     0,     0,   356,   109,     0,     0,     0,     0,     0,
       0,     0,     0,   578,   112,   113,     0,     0,     0,     0,
     576,     0,     0,     0,     0,     0,   114,    12,     0,   354,
     355,    15,    16,    17,    18,    19,    20,    21,    22,     0,
       0,     0,     0,     2,     0,   145,     0,     0,     0,   145,
     145,     0,     0,     0,     0,     0,   107,     0,     3,     0,
       0,     0,     0,     0,     0,     0,   145,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   578,
       0,   150,   768,   109,     0,   638,     0,     0,     0,     0,
       0,     0,     0,   112,   113,     0,   638,   578,     0,     0,
       0,     0,     0,     0,     0,   114,     0,     0,     0,     0,
     636,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   578,     0,     0,     0,   578,     0,
       0,     0,   578,     0,   638,     0,     0,   301,     0,   638,
       0,   145,     0,     0,     0,   603,     0,     0,     0,     0,
       0,   578,   578,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,   830,   578,     0,     0,   830,     0,     0,   830,   578,
       0,     0,     0,     0,     0,   402,     0,     0,     0,     0,
     638,   126,     0,     0,     0,     0,     0,     0,   126,     0,
       0,     0,     0,     0,     0,     0,   578,     0,   830,     0,
       0,     0,   830,     0,     0,     0,   830,     0,     0,     0,
      50,    51,    52,    53,    54,     0,   578,     0,     0,     0,
       0,     0,     0,    12,     0,   354,   355,    15,    16,    17,
      18,    19,    20,    21,    22,     0,     0,     0,     0,     0,
       0,     0,   830,    50,    51,    52,    53,    54,     0,     0,
     126,     0,   107,     0,     0,     0,     0,     0,     0,     0,
       0,   290,     0,     0,     0,   578,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   638,     1,     0,  2117,   109,
       0,     0,   750,     0,   387,   603,     0,     0,   126,   112,
     113,     0,     0,     0,     0,   578,     0,     0,   578,     0,
       0,   114,   578,     0,     0,     0,     0,     0,   145,     0,
       0,    12,     0,   354,   355,    15,    16,    17,    18,    19,
      20,    21,    22,   636,     0,     0,     0,     2,     0,     0,
       0,     0,     0,     0,     0,     0,   118,     0,     0,     0,
     107,     0,     3,   118,    12,     0,   354,   355,    15,    16,
      17,    18,    19,    20,    21,    22,     0,     0,     0,     0,
       0,     0,     0,   150,     0,     0,  1315,   109,     0,     0,
     603,     0,     0,   107,     0,   638,     0,  1316,   113,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   114,
       0,     0,     0,   126,     0,     0,     0,     0,     0,   356,
     109,     0,     0,     0,   578,   118,     0,     0,   578,     0,
     112,   113,     0,   272,     0,   636,   287,     0,     0,     0,
       0,     0,   114,   118,   578,   578,     0,     0,     0,     0,
       0,     0,     0,     0,   290,     0,   357,     0,     0,   385,
       0,     0,     0,   118,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   578,    50,    51,    52,    53,
      54,     0,     0,     0,     0,     0,     0,     0,   578,     0,
       0,   290,     0,     0,     0,     0,     0,     0,     0,     0,
     440,   578,     0,     0,     0,   578,     0,     0,     0,   578,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,  1973,     0,  1977,   473,     0,     0,
       0,     0,     0,     0,   638,     0,     0,     0,     0,     0,
       0,     0,     1,     0,     0,   578,     0,     0,     0,     0,
       0,     0,     0,     0,   290,     0,     0,   145,     0,     0,
       0,     0,     0,     0,   145,   145,     0,     0,   440,     0,
       0,   387,     0,     0,     0,     0,   573,    12,     0,   354,
     355,    15,    16,    17,    18,    19,    20,    21,    22,     0,
       0,     0,     0,     2,     0,   150,   473,   272,   272,     0,
       0,     0,     0,     0,     0,     0,   107,     0,     3,   287,
     440,     0,   287,     0,     0,     0,   650,     0,   671,     0,
       0,   301,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,  1884,   109,     0,     0,     0,     0,   573,     0,
       0,     0,   573,   112,   113,   576,   287,     0,     0,   385,
     404,     0,     0,   272,     0,   114,   440,     0,     0,     0,
       0,     0,     0,    12,     0,   354,   355,    15,    16,    17,
      18,    19,    20,    21,    22,     0,     0,   638,     0,     0,
       0,   357,   357,     0,   578,   578,     0,     0,     0,     0,
       0,   578,   107,     0,     0,   578,     0,     0,   578,     0,
       0,     0,   769,     0,     0,     0,     0,     0,     0,   573,
     118,     0,     0,     0,     0,     0,     0,     0,   768,   109,
       0,     0,     0,     0,   940,     0,   385,     0,   578,   112,
     113,     0,   578,     0,     0,     0,   578,     0,     0,     0,
       0,   114,   290,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   150,     0,     0,     0,     0,  1130,  2189,     0,
       0,   769,     0,     0,   287,   440,     0,   842,   290,     0,
       0,     0,   578,   473,     0,     0,   473,     0,   440,   440,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   473,
       0,     0,   440,   440,   440,   287,     0,   150,   473,     0,
       0,   150,   150,   290,   874,   842,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   150,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   267,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   473,     0,     0,     0,     0,
       0,     0,   290,     0,   290,     0,     0,     0,     0,     0,
     388,     0,   638,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   412,     0,   420,     0,   422,   830,   769,   842,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,   150,     0,     0,     0,   287,   573,   959,
     671,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   461,     0,
       0,     0,     0,   287,     0,     0,     0,     0,   440,     0,
     272,   272,     0,     0,     0,     0,     0,   404,     0,     0,
       0,     0,     0,     0,     0,     0,   573,     0,   999,     0,
       0,     0,     0,   290,   842,   440,     0,     0,   287,     0,
     671,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,   650,     0,     0,     0,   650,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   287,   573,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   573,     0,   573,
       0,   671,     0,     0,     0,   287,     0,   573,     0,   388,
       0,     0,   440,   573,     0,   678,     0,   422,     0,     0,
       0,     0,     0,     0,    50,    51,    52,    53,    54,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   473,     0,
     388,     0,   420,   422,   769,     0,   357,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,  2008,   357,   357,
     150,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   638,     0,     0,     0,     0,
       0,     0,     0,   769,   769,   769,     0,     0,     0,     0,
       0,     0,   473,   473,     0,     0,     0,   769,   287,   290,
       0,   126,     0,     0,     0,   126,     0,     0,    50,    51,
      52,    53,    54,     0,     0,     0,     0,   388,     0,   420,
     422,     0,     0,     0,     0,    12,     0,   354,   355,    15,
      16,    17,    18,    19,    20,    21,    22,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   290,   388,   107,     0,     0,   440,   388,     0,
       0,     0,     0,     0,     0,   440,     0,   638,     0,   287,
       0,   290,     0,     0,     0,     0,     0,     0,   440,     0,
    1315,   109,     0,     0,     0,     0,     0,     0,   874,   874,
       0,  1316,   113,     0,     0,     0,   388,     0,     0,     0,
       0,     0,     0,   114,     0,     0,     0,     0,     0,    12,
       0,   354,   355,    15,    16,    17,    18,    19,    20,    21,
      22,     0,     0,     0,     0,     0,   290,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   107,     0,
       0,     0,     0,     0,     0,     0,   290,     0,     0,     0,
       0,     0,     0,     0,   573,     0,   118,     0,     0,     0,
     440,     0,     0,     0,  1884,   109,     0,     0,     0,     0,
     388,   573,   959,     0,   959,   112,   113,     0,     0,     0,
       0,     0,     0,     0,   440,     0,     0,   114,     0,   150,
     473,   388,     0,   678,   422,     0,   150,   150,     0,     0,
       0,     0,     0,     0,     0,   126,     0,   573,     0,   573,
       0,     0,   287,     0,   287,     0,     0,     0,     0,     0,
       0,   388,     0,     0,     0,     0,   573,   650,   290,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   388,
       0,   650,     0,  1317,     0,   388,     0,     0,     0,     0,
       0,   388,     0,   678,   422,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   573,   999,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   578,     0,     0,
       0,   573,     0,     0,     0,     0,     0,     0,     0,     0,
       0,   388,   678,   126,     0,     0,     0,     0,     0,     0,
       0,   573,   388,     0,   940,   126,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     388,     0,     0,     0,     0,   461,     0,     0,     0,     0,
       0,     0,   769,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   769,     0,   769,   769,     0,
       0,     0,     0,     0,   290,   290,     0,     0,     0,   388,
     440,     0,   175,     0,     0,     0,     0,     0,     0,   175,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     573,     0,     0,   573,     0,   290,   388,     0,     0,     0,
       0,   440,     0,     0,     0,     0,   388,     0,   290,     0,
       0,     0,     0,     0,     0,   874,     0,   874,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   388,     0,     0,   388,   388,     0,
       0,   175,     0,     0,     0,     0,     0,     0,     0,     0,
     388,     0,     0,     0,   126,     0,     0,     0,   473,   331,
       0,     0,     0,   388,     0,     0,     0,     0,   769,   842,
     440,     0,     0,     0,   473,     0,     0,     0,     0,   175,
       0,   959,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   126,     0,     0,     0,   573,
     573,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
    1317,   290,  1317,   331,     0,     0,     0,     0,     0,     0,
     573,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,   573,     0,     0,     0,     0,     0,   387,
     126,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   175,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   126,     0,     0,
       0,     0,     0,     0,   290,   290,     0,     0,     0,   440,
       0,     0,   331,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   959,   630,     0,     0,   388,
       0,     0,   661,     0,     0,     0,   388,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   388,     0,     0,     0,     0,     0,   692,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     473,     0,   126,     0,     0,     0,     0,   388,     0,     0,
       0,     0,   388,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   473,   287,     0,     0,     0,
       0,   753,     0,     0,     0,     0,     0,     0,   753,     0,
       0,     0,     0,     0,     0,     0,     0,   126,     0,     0,
       0,   126,   126,     0,   385,   118,   331,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   769,   126,     0,
     440,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   440,     0,     0,     0,     0,     0,   388,   573,
     573,   387,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,   331,   126,     0,     0,  1317,     0,  1317,  1317,   331,
       0,     0,   331,     0,   331,   331,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   331,     0,     0,   331,   331,
     331,     0,     0,   126,   331,     0,   388,     0,     0,     0,
     753,     0,     0,     0,     0,     0,     0,   118,     0,     0,
       0,     0,     0,     0,     0,     0,   440,     0,     0,     0,
       0,     0,     0,     0,     0,   440,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,   387,   126,     0,     0,
       0,   331,     0,     0,     0,     0,     0,     0,     0,     0,
     388,     0,   473,     0,     0,     0,   473,   473,     0,     0,
       0,     0,   388,     0,     0,     0,     0,     0,     0,     0,
     473,     0,     0,   473,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,  1553,   661,   385,     0,     0,     0,
       0,     0,    50,    51,    52,    53,    54,     0,     0,     0,
       0,     0,     0,   388,     0,     0,     0,   440,     0,     0,
       0,     0,     0,     0,   331,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,   753,   987,     0,   753,
     990,     0,   994,     0,   183,     0,     0,   184,   118,   185,
     186,     0,   187,     0,     0,   473,   387,     0,     0,     0,
     440,     0,     0,     0,  1886,   842,     0,   661,     0,   188,
     126,   661,   661,     0,     0,     0,     0,     0,   661,     0,
       0,     0,     0,     0,     0,     0,     0,     0,  1047,     0,
       0,   842,   440,     0,     0,     0,     0,     0,     0,   189,
     190,   191,     0,   192,   193,   104,   105,    15,    16,    17,
      18,    19,    20,    21,    22,   194,   195,   196,   630,     0,
     197,   198,   199,     0,   200,   201,     0,     0,     0,     0,
       0,     0,   107,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   331,     0,     0,     0,     0,     0,
       0,     0,     0,   753,     0,     0,     0,   753,   202,     0,
       0,   110,   203,     0,     0,     0,     0,     0,   204,   112,
    1554,   205,   206,   207,   208,     0,     0,     0,     0,     0,
       0,     0,  1886,   440,  1886,     0,     0,     0,     0,  1886,
       0,  1886,     0,   753,     0,     0,     0,     0,   331,   331,
       0,     0,     0,     0,     0,   388,     0,     0,     0,     0,
       0,   842,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   473,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     440,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,   331,     0,     0,     0,     0,   388,     0,
       0,   331,  2056,     0,     0,     0,     0,     0,  1886,     0,
       0,  1886,  1886,     0,   630,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   753,   753,     0,     0,     0,   126,
       0,     0,     0,     0,     0,     0,   126,   126,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   440,     0,  2118,   842,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
    2056,  2056,   175,     0,     0,     0,   175,     0,     0,     0,
       0,     0,     0,     0,  1886,     0,     0,   994,   661,     0,
     661,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     331,     0,     0,     0,     0,     0,   331,   388,     0,     0,
     753,  1277,     0,   753,  1280,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,  2118,  2118,     0,     0,     0,     0,     0,     0,
       0,     0,     0,   661,   156,   661,     0,     0,     0,     0,
       0,   156,     0,     0,     0,  2056,     0,   661,     0,     0,
       0,     0,     0,     0,   473,     0,     0,     0,     0,     0,
       0,   440,   440,     0,     0,     0,   388,     0,     0,     0,
       0,   994,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   388,  2118,   769,     0,     0,     0,     0,     0,
       0,     0,     0,   156,     0,     0,     0,     0,     0,     0,
    2056,   753,     0,     0,     0,   753,     0,     0,     0,     0,
       0,   156,   753,  1354,     0,     0,   753,  1358,     0,     0,
     753,  1362,     0,     0,     0,     0,     0,     0,     0,     0,
    1365,   156,     0,     0,     0,     0,     0,     0,     0,     0,
     419,     0,   753,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,   175,     0,     0,     0,
       0,     0,     0,     0,   156,     0,     0,     0,   156,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   331,     0,     0,
       0,     0,     0,     0,     0,   156,     0,     0,     0,     0,
       0,   753,   388,   753,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,   155,     0,     0,   156,     0,     0,     0,
     155,     0,     0,     0,   175,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,   175,     0,     0,     0,
     331,     0,     0,     0,   156,     0,     0,   661,     0,     0,
       0,     0,   388,     0,     0,     0,     0,     0,   156,     0,
       0,     0,     0,     0,     0,   477,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   155,   388,   422,     0,     0,     0,     0,     0,
     753,  1544,     0,   661,   661,  1551,     0,     0,     0,     0,
     155,   156,     0,     0,   156,     0,   388,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     155,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,   753,  1581,     0,   753,  1585,     0,   156,
     753,  1589,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,   155,     0,     0,   156,   155,   156,     0,
       0,     0,     0,     0,   156,   753,     0,     0,   156,     0,
       0,     0,     0,     0,     0,   175,     0,     0,     0,     0,
     156,     0,     0,     0,   155,     0,     0,     0,     0,     0,
       0,   661,     0,     0,     0,     0,     0,     0,     0,     0,
       0,   753,  1625,     0,     0,     0,     0,   156,     0,     0,
       0,   156,     0,   156,     0,     0,   388,     0,     0,     0,
       0,   156,     0,     0,   156,   155,   156,   156,     0,     0,
       0,     0,     0,     0,     0,     0,   175,   156,     0,     0,
     156,   156,   156,     0,     0,     0,   156,     0,     0,     0,
       0,     0,     0,   155,     0,     0,     0,     0,     0,     0,
       0,   331,     0,     0,   388,     0,     0,   155,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,   175,     0,   156,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,   331,     0,     0,     0,
     155,   477,     0,   155,   477,     0,     0,     0,   175,     0,
       0,     0,     0,     0,     0,     0,     0,   477,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   155,     0,
       0,   477,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   155,     0,   155,     0,     0,
       0,     0,     0,   155,     0,     0,   156,   155,     0,     0,
       0,     0,     0,   477,     0,     0,     0,     0,     0,   155,
       0,     0,     0,   175,     0,     0,     0,     0,     0,     0,
       0,     0,   331,   156,     0,     0,   930,     0,     0,     0,
       0,   331,     0,     0,     0,     0,   155,     0,     0,     0,
     155,     0,   155,     0,     0,     0,     0,     0,     0,     0,
     155,     0,     0,   155,     0,   155,   155,     0,   175,     0,
       0,     0,   175,   175,     0,     0,   155,     0,     0,   155,
     155,   155,     0,     0,     0,   155,   331,     0,     0,   175,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     156,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,   156,     0,     0,     0,
       0,     0,   155,   175,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   175,     0,     0,     0,     0,     0,
       0,   331,     0,     0,     0,     0,   331,     0,     0,     0,
     156,   156,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   156,     0,     0,     0,   175,     0,
       0,     0,     0,     0,     0,   155,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   156,     0,     0,     0,     0,     0,
       0,     0,   155,     0,   156,   156,     0,     0,     0,     0,
       0,     0,     0,   156,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,   156,     0,     0,     0,
    1136,  1138,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,   160,     0,     0,     0,
       0,     0,     0,   160,     0,     0,     0,     0,     0,   331,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   155,
       0,     0,   753,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   155,     0,     0,     0,     0,
       0,   175,     0,     0,   156,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   160,   331,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   156,   160,     0,     0,     0,     0,   156,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   753,   155,
     155,     0,     0,   160,     0,   753,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,   155,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,   160,     0,     0,     0,
     160,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,   155,     0,     0,     0,     0,   331,     0,
     753,     0,     0,   155,   155,     0,     0,   160,     0,     0,
       0,     0,   155,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   155,   753,   753,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   753,
       0,     0,     0,     0,     0,     0,     0,     0,   160,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,   160,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   753,   753,
     160,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,   155,     0,     0,     0,     0,     0,     0,
       0,   753,     0,     0,     0,     0,     0,     0,     0,     0,
     175,     0,     0,     0,     0,     0,     0,   175,   175,   156,
       0,   155,     0,   160,     0,     0,   160,   155,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   753,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,   160,   753,  2240,     0,     0,   753,     0,     0,     0,
       0,     0,     0,     0,     0,     0,   156,     0,   160,     0,
     160,     0,     0,     0,     0,     0,   160,     0,     0,     0,
     160,     0,   156,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   160,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   160,
       0,     0,     0,   160,     0,   160,     0,     0,     0,     0,
       0,     0,     0,   160,     0,     0,   160,     0,   160,   160,
       0,     0,  2264,     0,     0,     0,     0,     0,     0,   160,
       0,     0,   160,   160,   160,     0,     0,     0,   160,  -886,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,  -886,     0,     0,  -886,
       0,  -886,  -886,     0,  -886,   160,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   155,  -886,
       1,  -886,  -886,     0,  -886,  -265,  -265,  -886,  -886,  -886,
    -886,  -886,  -886,  -886,     0,  -886,  -886,  -886,  -886,  -886,
    -886,  -886,  -886,  -886,  -886,  -886,  -886,  -886,     0,  -886,
       0,  -886,  -886,  -886,     0,  -886,  -886,  -886,  -886,  -886,
    -886,  -886,  -886,  -886,  -886,  -886,  -886,  -886,  -886,  -886,
    -886,     2,  -886,  -886,  -886,   155,  -886,  -886,   156,     0,
       0,     0,     0,     0,  -886,     0,     3,     0,   160,     0,
    1595,   155,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,   156,     0,     0,     0,     0,     0,  -265,
    -886,     0,     0,  -886,  -886,   160,     0,     0,  -886,     0,
    -886,  -886,  -886,  -886,  -886,  -886,  -886,     0,     0,     0,
       0,     0,     0,   156,     0,  -886,     0,     0,     0,     0,
      50,    51,    52,    53,    54,     0,     0,    56,   156,    57,
      58,    59,    60,    61,    62,    63,    64,    65,    66,    67,
      68,    69,    70,    71,    72,    73,    74,    75,    76,    77,
      78,    79,    80,    81,    82,    83,    84,    85,    86,    87,
    -512,  -512,   160,  -512,    88,     0,    89,     0,     0,  -512,
       0,     0,     0,   477,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     1,     0,   160,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   156,     0,     0,     0,     0,
       0,     0,     0,     0,   156,     0,     0,     0,     0,     0,
       0,     0,     0,   156,     0,     0,     0,     2,     0,     0,
       0,     0,   160,   160,     0,     0,     0,     0,     0,     0,
       0,     0,     3,     0,     0,     0,     0,     0,     0,     0,
     156,     0,     0,     0,   156,   156,   160,   155,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   156,     0,
       0,   156,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   155,     0,     0,     0,   160,     0,     0,     0,
       0,     0,     0,     0,     0,     0,   160,   160,     0,     0,
       0,     0,     0,     0,     0,   160,     0,     0,     0,     0,
       0,     0,   155,     0,     0,     0,     0,     0,   160,     0,
       0,     0,     0,     0,     0,     0,     0,   155,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
    1780,  1788,     0,     0,  1780,  1799,   156,     0,     0,     0,
    1806,     0,     0,   156,  1810,     0,   156,     0,   156,  1814,
       0,  1799,     0,     0,     0,     0,     0,     0,     0,     0,
     236,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     156,     0,     0,     0,     0,     0,   160,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   155,     0,     0,     0,     0,     0,
       0,     0,     0,   155,   160,     0,     0,     0,     0,     0,
     160,     0,   155,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   288,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   155,
       0,     0,     0,   155,   155,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,  1905,     0,   155,     0,     0,
     155,   156,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,  1921,  1923,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,   156,     0,  1943,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,   487,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   155,     0,     0,     0,     0,
       0,     0,   155,     0,     0,   155,     0,   155,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   155,
       0,  1995,     0,     0,   599,  1998,     0,  2000,     0,     0,
    2004,  2010,     0,  1799,     0,     0,     0,   622,  2021,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,   160,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   288,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,   715,     0,   715,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   160,     0,
     155,     0,     0,     0,     0,     0,     0,     0,     0,  2099,
       0,     0,     0,     0,   160,     0,  2106,     0,     0,     0,
       0,  2108,  2109,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   155,     0,  2131,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   156,     0,     0,     0,     0,     0,     0,   156,
     156,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   839,     0,     0,     0,     0,     0,     0,     0,
       0,     0,  2162,     0,  2165,     0,     0,  2167,  2169,  2170,
     857,     0,     0,     0,     0,  2175,  2177,     0,     0,     0,
       0,     0,     0,   622,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   889,     0,   891,     0,     0,     0,
       0,     0,     0,   236,     0,   902,   236,   318,     0,     0,
       0,     0,  1780,     0,   334,     0,     0,     0,     0,     0,
     907,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     396,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,  2221,  2223,  2225,     0,     0,   236,     0,
       0,     0,     0,   937,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     160,   444,     0,     0,     0,   288,     0,     0,     0,  2249,
    2251,  2253,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   160,     0,     0,   484,     0,
       0,   622,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   160,  1000,  1002,     0,   288,
       0,   155,     0,     0,     0,     0,   622,     0,   155,   155,
     160,     0,     0,     0,     0,     0,     0,   581,     0,     0,
     288,     0,  1025,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   334,     0,     0,
       0,     0,     0,   288,     0,     0,     0,     0,     0,     0,
     318,     0,     0,   642,     0,     0,     0,     0,     0,   674,
       0,     0,     0,   288,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   688,
     839,     0,     0,   694,   487,   715,     0,   318,     0,     0,
     701,   715,     0,     0,     0,     0,   599,   160,     0,     0,
       0,     0,     0,     0,     0,     0,   160,     0,     0,     0,
       0,     0,     0,     0,     0,   160,     0,     0,     0,     0,
       0,     0,     0,  1120,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   160,     0,     0,     0,   160,   160,     0,     0,
     318,   334,     0,     0,     0,     0,   288,     0,     0,     0,
     160,     0,     0,   160,     0,     0,     0,   396,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   581,   334,     0,   843,     0,
       0,     0,     0,     0,   334,     0,     0,   484,     0,   484,
     334,     0,     0,     0,     0,     0,     0,   288,     0,     0,
     484,     0,     0,   484,   484,   484,   581,     0,   160,   334,
       0,     0,     0,     0,  1185,   160,   701,     0,   160,     0,
     160,     0,     0,     0,     0,     0,   902,     0,     0,   902,
     236,  1206,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   383,     0,   715,
       0,     0,   160,     0,     0,     0,   334,    50,    51,    52,
      53,    54,     0,     0,    56,     0,    57,    58,    59,    60,
      61,    62,    63,    64,    65,    66,    67,    68,    69,    70,
      71,    72,    73,    74,    75,    76,    77,    78,    79,    80,
      81,    82,    83,    84,    85,    86,    87,  -513,  -513,     0,
    -513,    88,     0,    89,     0,     0,  -513,     0,   318,   642,
       0,   960,     0,     0,     0,     0,     0,     0,  1272,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   318,     0,     0,     0,     0,   334,
     622,     0,     0,   160,     0,     0,  1293,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   996,     0,   674,
     104,   105,     0,     0,     0,     0,     0,     0,     0,   318,
       0,  1008,     0,     0,     0,     0,  1939,     0,     0,     0,
       0,     0,     0,     0,     0,   160,     0,   107,     0,     0,
       0,     0,     0,  1649,  1000,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,   581,   642,     0,     0,
       0,     0,     0,     0,     0,     0,   110,   698,   318,   715,
     318,     0,     0,     0,   112,   113,   581,     0,  1065,     0,
     183,     0,  1341,   184,   581,   185,   186,     0,   187,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,  1444,     0,   188,  1446,     0,  1447,   334,
       0,  1448,  1449,  1450,  1451,  1452,  1453,  1454,     0,  1455,
    1456,  1457,  1458,  -364,  -364,  1459,  1460,  1461,  1462,  1463,
    1464,  1465,     0,  1466,     0,   189,   190,   191,     0,   709,
     193,  1467,  1468,    15,    16,    17,    18,    19,    20,    21,
      22,   194,   195,   196,  1469,     0,   197,   198,   199,     0,
     200,   201,     0,   334,   334,     0,     0,     0,   107,   318,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   715,     0,  1470,     0,     0,   110,   203,     0,
       0,     0,   240,     0,   204,   112,   113,   205,   206,   207,
     208,     0,     0,  1435,     0,     0,     0,     0,     0,  -201,
       0,   183,     0,     0,   184,     0,   185,   186,   334,   187,
       0,     0,     0,     0,     0,     0,   484,     0,     0,     0,
     581,     0,   599,     0,     0,     0,   188,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   160,     0,     0,     0,     0,     0,
       0,   160,   160,     0,     0,     0,   189,   190,   191,     0,
     192,   193,   104,   105,    15,    16,    17,    18,    19,    20,
      21,    22,   194,   195,   196,     0,     0,   197,   198,   199,
    1556,   200,   201,     0,     0,     0,     0,     0,     0,   107,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   318,     0,     0,   715,     0,
       0,     0,     0,     0,     0,   202,     0,     0,   110,   203,
       0,     0,   996,     0,     0,   204,   112,   113,   205,   206,
     207,   208,     0,     0,     0,   334,     0,     0,   209,     0,
       0,   334,  1596,     0,  1597,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   318,     0,
    1289,     0,     0,   581,     0,   642,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   318,     0,     0,
       0,     0,     0,     0,     0,     0,  2264,     0,     0,     0,
     715,     0,  1435,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,  -886,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,   996,   960,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   318,     0,     0,     0,     0,  1670,  1670,     0,
    -886,     0,     0,  -886,   622,  -886,  -886,     0,  -886,     0,
       0,     0,   318,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,  -886,     1,  -886,  -886,     0,  -886,  -266,
    -266,  -886,  -886,  -886,  -886,  -886,  -886,  -886,     0,  -886,
    -886,  -886,  -886,  -886,  -886,  -886,  -886,  -886,  -886,  -886,
    -886,  -886,     0,  -886,     0,  -886,  -886,  -886,     0,  -886,
    -886,  -886,  -886,  -886,  -886,  -886,  -886,  -886,  -886,  -886,
    -886,  -886,  -886,  -886,  -886,     2,  -886,  -886,  -886,     0,
    -886,  -886,     0,     0,     0,  1724,  1725,     0,  -886,     0,
       3,   581,     0,     0,   318,     0,     0,     0,     0,     0,
       0,     0,   484,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,  -266,  -886,     0,     0,  -886,  -886,     0,
       0,     0,  -886,     0,  -886,  -886,  -886,  -886,  -886,  -886,
    -886,     0,     0,     0,     0,     0,     0,     0,     0,  -886,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,  1766,     0,     0,  1768,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,   236,     0,   334,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   715,     0,     0,     0,     0,     0,   599,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     318,   318,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,   318,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   318,     0,     0,     0,     0,     0,
       0,     0,     0,     0,  1868,     0,     0,     0,     0,     0,
       0,     0,     0,   599,     0,     0,    39,     0,    40,    41,
      42,    43,    44,    45,    46,    47,    48,    49,    50,    51,
      52,    53,    54,    55,     0,    56,     0,    57,    58,    59,
      60,    61,    62,    63,    64,    65,    66,    67,    68,    69,
      70,    71,    72,    73,    74,    75,    76,    77,    78,    79,
      80,    81,    82,    83,    84,    85,    86,    87,  -512,  -512,
       0,  -512,    88,     0,    89,     0,     0,  -512,     0,    90,
      91,    92,    93,    94,    95,    96,    97,    98,  1936,     0,
       0,    99,     0,     0,     0,   100,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,   715,     0,     0,     0,     0,     0,     0,
       0,     0,     0,   101,     0,     0,   484,   318,   102,   103,
       0,   104,   105,    15,    16,    17,    18,    19,    20,    21,
      22,     0,     0,     0,   106,     0,     0,     0,  1975,     0,
       0,     0,     0,     0,     0,   396,     0,     0,   107,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,   334,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   108,   109,     0,   110,   111,     0,
     318,   318,     0,     0,     0,   112,   113,   263,    42,    43,
      44,    45,    46,    47,    48,    49,     0,   114,     0,   115,
       0,    55,     0,    56,     0,    57,    58,    59,    60,    61,
      62,    63,    64,    65,    66,    67,    68,    69,    70,    71,
      72,    73,    74,    75,    76,    77,    78,    79,    80,    81,
      82,    83,    84,    85,    86,    87,   378,   379,     0,   380,
      88,     0,    89,     0,     0,   381,     0,     0,    91,    92,
      93,    94,    95,    96,    97,     0,     0,   484,     0,     0,
       0,     0,     0,     0,     0,     0,   484,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,   236,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,   334,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   396,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,  1649,     0,  -488,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,  -488,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   183,
       0,     0,   184,     0,   185,   186,   334,   187,     0,     0,
       0,   484,     0,     0,     0,     0,   701,     0,     0,     0,
       0,     0,  1444,     0,   188,  1446,     0,  1447,  1988,  1989,
    1448,  1449,  1450,  1451,  1452,  1453,  1454,     0,  1455,  1456,
    1457,  1458,   396,     0,  1459,  1460,  1461,  1462,  1463,  1464,
    1465,     0,  1466,     0,   189,   190,   191,     0,   709,   193,
    1467,  1468,    15,    16,    17,    18,    19,    20,    21,    22,
     194,   195,   196,  1469,     0,   197,   198,   199,     0,   200,
     201,     0,     0,     0,     0,     0,     0,   107,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,  1470,     0,     0,   110,   203,     0,     0,
       0,   240,     0,   204,   112,   113,   205,   206,   207,   208,
       0,     0,     0,     0,   484,     0,     0,     0,  -201,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   396,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,   484,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,  1230,     0,  -886,  -886,  -886,  -886,  -886,  -886,
    -886,  -886,  -886,  -886,  -886,  -886,  -886,  -886,  -886,  -886,
       0,  -886,     0,  -886,  -886,  -886,  -886,  -886,  -886,  -886,
    -886,  -886,  -886,  -886,  -886,  -886,  -886,  -886,  -886,  -886,
    -886,  -886,  -886,  -886,  -886,  -886,  -886,  -886,  -886,  -886,
    -886,  -886,  -886,  -886,  -886,  -886,  -886,  -886,  -886,  -886,
    -886,  -886,  -886,  -886,  -886,  -886,  -886,  -886,  -886,  -886,
    -886,  -886,  -886,  -886,     0,     0,     0,  -886,     0,  -886,
       1,  -886,  -886,   484,  -886,     0,   701,  -886,  -886,  -886,
    -886,  -886,  -886,  -886,     0,  -886,  -886,  -886,  -886,  -886,
    -886,  -886,  -886,  -886,  -886,  -886,  -886,  -886,     0,  -886,
       0,  -886,  -886,  -886,  -886,  -886,  -886,  -886,  -886,  -886,
    -886,  -886,  -886,  -886,  -886,  -886,  -886,  -886,  -886,  -886,
    -886,     2,  -886,  -886,  -886,     0,  -886,  -886,     0,     0,
       0,     0,     0,     0,  -886,     0,     3,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,  1441,
    -886,     0,     0,  -886,  -886,     0,     0,     0,  -886,     0,
    -886,  -886,  -886,  -886,  -886,  -886,  -886,     0,     0,     0,
       0,     0,     0,     0,  1230,  -886,  -886,  -886,  -886,  -886,
    -886,  -886,  -886,  -886,  -886,  -886,  -886,  -886,  -886,  -886,
    -886,  -886,     0,  -886,     0,  -886,  -886,  -886,  -886,  -886,
    -886,  -886,  -886,  -886,  -886,  -886,  -886,  -886,  -886,  -886,
    -886,  -886,  -886,  -886,  -886,  -886,  -886,  -886,  -886,  -886,
    -886,  -886,  -886,  -886,  -886,  -886,  -886,  -886,  -886,  -886,
    -886,  -886,  -886,  -886,  -886,  -886,  -886,  -886,  -886,  -886,
    -886,  -886,  -886,  -886,  -886,  -886,     0,     0,     0,  -886,
       0,  -886,     1,  -886,  -886,     0,  -886,     0,     0,  -886,
    -886,  -886,  -886,  -886,  -886,  -886,     0,  -886,  -886,  -886,
    -886,  -886,  -886,  -886,  -886,  -886,  -886,  -886,  -886,  -886,
       0,  -886,     0,  -886,  -886,  -886,  -886,  -886,  -886,  -886,
    -886,  -886,  -886,  -886,  -886,  -886,  -886,  -886,  -886,  -886,
    -886,  -886,  -886,     2,  -886,  -886,  -886,     0,  -886,  -886,
       0,     0,     0,     0,     0,     0,  -886,     0,     3,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,  -886,     0,     0,  -886,  -886,     0,     0,     0,
    -886,     0,  -886,  -886,  -886,  -886,  -886,  -886,  -886,     0,
       0,     0,     0,     0,     0,     0,     0,  -886,    40,   263,
      42,    43,    44,    45,    46,    47,    48,    49,    50,    51,
      52,    53,    54,  1443,     0,    56,     0,    57,    58,    59,
      60,    61,    62,    63,    64,    65,    66,    67,    68,    69,
      70,    71,    72,    73,    74,    75,    76,    77,    78,    79,
      80,    81,    82,    83,    84,    85,    86,    87,     0,     0,
     183,     0,    88,   184,    89,   185,   186,     0,   187,    90,
      91,    92,    93,    94,    95,    96,    97,    98,     0,     0,
       0,    99,     0,  1444,     0,  1445,  1446,     0,  1447,     0,
       0,  1448,  1449,  1450,  1451,  1452,  1453,  1454,     0,  1455,
    1456,  1457,  1458,  -364,  -364,  1459,  1460,  1461,  1462,  1463,
    1464,  1465,     0,  1466,     0,   189,   190,   191,   102,   709,
     193,  1467,  1468,    15,    16,    17,    18,    19,    20,    21,
      22,   194,   195,   196,  1469,     0,   197,   198,   199,     0,
     200,   201,     0,     0,     0,     0,     0,     0,   107,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,  1470,     0,     0,   110,  1471,     0,
       0,     0,   240,     0,   204,   112,   113,   205,   206,   207,
     208,     0,     0,     0,     0,     0,     0,     0,     0,  -201,
      40,   263,    42,    43,    44,    45,    46,    47,    48,    49,
      50,    51,    52,    53,    54,    55,     0,    56,     0,    57,
      58,    59,    60,    61,    62,    63,    64,    65,    66,    67,
      68,    69,    70,    71,    72,    73,    74,    75,    76,    77,
      78,    79,    80,    81,    82,    83,    84,    85,    86,    87,
       0,     0,   183,     0,    88,   184,    89,   185,   186,     0,
     187,    90,    91,    92,    93,    94,    95,    96,    97,    98,
       0,     0,     0,    99,     0,     0,     0,   188,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   189,   190,   191,
     102,   192,   193,   104,   105,    15,    16,    17,    18,    19,
      20,    21,    22,   194,   195,   196,     0,     0,   197,   198,
     199,     0,   200,   201,     0,     0,     0,     0,     0,     0,
     107,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,  1792,  1793,     0,     0,  1794,
    1795,     0,     0,     0,     0,     0,   202,  1796,  1797,   110,
    1471,     0,     0,     0,     0,     0,   204,   112,   113,   205,
     206,   207,   208,     0,     0,     0,     0,     0,     0,     0,
       0,  1798,    40,   263,    42,    43,    44,    45,    46,    47,
      48,    49,    50,    51,    52,    53,    54,    55,     0,    56,
       0,    57,    58,    59,    60,    61,    62,    63,    64,    65,
      66,    67,    68,    69,    70,    71,    72,    73,    74,    75,
      76,    77,    78,    79,    80,    81,    82,    83,    84,    85,
      86,    87,     0,     0,   183,     0,    88,   184,    89,   185,
     186,     0,   187,    90,    91,    92,    93,    94,    95,    96,
      97,    98,     0,     0,     0,    99,     0,     0,     0,   188,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   189,
     190,   191,   102,   192,   193,   104,   105,    15,    16,    17,
      18,    19,    20,    21,    22,   194,   195,   196,     0,     0,
     197,   198,   199,     0,   200,   201,     0,     0,     0,     0,
       0,     0,   107,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,  1792,  1793,     0,
       0,  1794,  1795,     0,     0,     0,     0,     0,   202,  1796,
       0,   110,  1471,     0,     0,     0,     0,     0,   204,   112,
     113,   205,   206,   207,   208,     0,     0,     0,     0,     0,
       0,     0,     0,  1798,   383,   263,    42,    43,    44,    45,
      46,    47,    48,    49,    50,    51,    52,    53,    54,     0,
       0,    56,     0,    57,    58,    59,    60,    61,    62,    63,
      64,    65,    66,    67,    68,    69,    70,    71,    72,    73,
      74,    75,    76,    77,    78,    79,    80,    81,    82,    83,
      84,    85,    86,    87,  -513,  -513,     0,  -513,    88,     0,
      89,     0,     0,  -513,    50,    51,    52,    53,    54,     0,
       0,    56,     0,    57,    58,    59,    60,    61,    62,    63,
      64,    65,    66,    67,    68,    69,    70,    71,    72,    73,
      74,    75,    76,    77,    78,    79,    80,    81,    82,    83,
      84,    85,    86,    87,  -513,  -513,     0,  -513,    88,     0,
      89,     0,     0,  -513,     0,    12,     0,   104,   105,    15,
      16,    17,    18,    19,    20,    21,    22,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   107,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     108,   109,     0,   110,   384,     0,     0,     0,  -855,     0,
       0,   112,   113,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,   114,   383,   263,    42,    43,    44,    45,
      46,    47,    48,    49,    50,    51,    52,    53,    54,     0,
       0,    56,     0,    57,    58,    59,    60,    61,    62,    63,
      64,    65,    66,    67,    68,    69,    70,    71,    72,    73,
      74,    75,    76,    77,    78,    79,    80,    81,    82,    83,
      84,    85,    86,    87,  -513,  -513,     0,  -513,    88,     0,
      89,     0,     0,  -513,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,    12,     0,   104,   105,    15,
      16,    17,    18,    19,    20,    21,    22,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   107,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     108,   109,     0,   110,   384,     0,     0,     0,     0,     0,
       0,   112,   113,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,   114,   263,    42,    43,    44,    45,    46,
      47,    48,    49,    50,    51,    52,    53,    54,    55,     0,
      56,     0,    57,    58,    59,    60,    61,    62,    63,    64,
      65,    66,    67,    68,    69,    70,    71,    72,    73,    74,
      75,    76,    77,    78,    79,    80,    81,    82,    83,    84,
      85,    86,    87,     0,     0,     0,     0,    88,     0,    89,
       0,     0,     0,     0,   283,    91,    92,    93,    94,    95,
      96,    97,     0,     0,     0,     0,     0,     0,     0,     1,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,    12,     0,   104,   105,    15,    16,
      17,    18,    19,    20,    21,    22,     0,     0,     0,     0,
       2,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,   107,     0,     3,   822,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,  1012,
     109,  -714,   110,   647,     0,     0,     0,     0,     0,     0,
     112,   113,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   114,   263,    42,    43,    44,    45,    46,    47,
      48,    49,    50,    51,    52,    53,    54,     0,     0,    56,
       0,    57,    58,    59,    60,    61,    62,    63,    64,    65,
      66,    67,    68,    69,    70,    71,    72,    73,    74,    75,
      76,    77,    78,    79,    80,    81,    82,    83,    84,    85,
      86,    87,  -513,  -513,     0,  -513,    88,     0,    89,     0,
       0,  -513,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,    12,     0,   104,   105,    15,    16,    17,
      18,    19,    20,    21,    22,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   107,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   108,   109,
       0,   110,   384,     0,     0,     0,  -859,     0,     0,   112,
     113,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,   114,   263,    42,    43,    44,    45,    46,    47,    48,
      49,    50,    51,    52,    53,    54,     0,     0,    56,     0,
      57,    58,    59,    60,    61,    62,    63,    64,    65,    66,
      67,    68,    69,    70,    71,    72,    73,    74,    75,    76,
      77,    78,    79,    80,    81,    82,    83,    84,    85,    86,
      87,  -513,  -513,     0,  -513,    88,     0,    89,     0,     0,
    -513,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,    12,     0,   104,   105,    15,    16,    17,    18,
      19,    20,    21,    22,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,   107,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   108,   109,     0,
     110,   384,     0,     0,     0,     0,     0,     0,   112,   113,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     114,    40,   263,    42,    43,    44,    45,    46,    47,    48,
      49,    50,    51,    52,    53,    54,    55,     0,    56,     0,
      57,    58,    59,    60,    61,    62,    63,    64,    65,    66,
      67,    68,    69,    70,    71,    72,    73,    74,    75,    76,
      77,    78,    79,    80,    81,    82,    83,    84,    85,    86,
      87,     0,     0,   183,     0,    88,   184,    89,   185,   186,
       0,   187,    90,    91,    92,    93,    94,    95,    96,    97,
      98,     0,     0,     0,    99,     0,     0,     0,   188,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   189,   190,
     191,   102,   192,   193,   104,   105,    15,    16,    17,    18,
      19,    20,    21,    22,   194,   195,   196,     0,     0,   197,
     198,   199,     0,   200,   201,     0,     0,     0,     0,     0,
       0,   107,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   202,     0,  1790,
     110,  1471,     0,     0,     0,     0,     0,   204,   112,   113,
     205,   206,   207,   208,    40,   263,    42,    43,    44,    45,
      46,    47,    48,    49,    50,    51,    52,    53,    54,    55,
       0,    56,     0,    57,    58,    59,    60,    61,    62,    63,
      64,    65,    66,    67,    68,    69,    70,    71,    72,    73,
      74,    75,    76,    77,    78,    79,    80,    81,    82,    83,
      84,    85,    86,    87,     0,     0,   183,     0,    88,   184,
      89,   185,   186,     0,   187,    90,    91,    92,    93,    94,
      95,    96,    97,    98,     0,     0,     0,    99,     0,     0,
       0,   188,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,   189,   190,   191,   102,   192,   193,   104,   105,    15,
      16,    17,    18,    19,    20,    21,    22,   194,   195,   196,
       0,     0,   197,   198,   199,     0,   200,   201,     0,     0,
       0,     0,     0,     0,   107,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     202,     0,     0,   110,  1471,     0,     0,     0,     0,     0,
     204,   112,   113,   205,   206,   207,   208,   263,    42,    43,
      44,    45,    46,    47,    48,    49,    50,    51,    52,    53,
      54,    55,     0,    56,     0,    57,    58,    59,    60,    61,
      62,    63,    64,    65,    66,    67,    68,    69,    70,    71,
      72,    73,    74,    75,    76,    77,    78,    79,    80,    81,
      82,    83,    84,    85,    86,    87,     0,     0,   183,     0,
      88,   184,    89,   185,   186,     0,   187,   283,    91,    92,
      93,    94,    95,    96,    97,     0,     0,     0,     0,     0,
       0,     0,     0,   188,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,   189,   190,   191,     0,   192,   193,   104,
     105,    15,    16,    17,    18,    19,    20,    21,    22,   194,
     195,   196,     0,     0,   197,   198,   199,     0,   200,   201,
       0,     0,     0,     0,     0,     0,   107,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   202,   485,     0,   110,   284,   621,   486,     0,
       0,     0,   204,   112,   286,   205,   206,   207,   208,   263,
      42,    43,    44,    45,    46,    47,    48,    49,    50,    51,
      52,    53,    54,    55,     0,    56,     0,    57,    58,    59,
      60,    61,    62,    63,    64,    65,    66,    67,    68,    69,
      70,    71,    72,    73,    74,    75,    76,    77,    78,    79,
      80,    81,    82,    83,    84,    85,    86,    87,     0,     0,
     183,     0,    88,   184,    89,   185,   186,     0,   187,   283,
      91,    92,    93,    94,    95,    96,    97,     0,     0,     0,
       0,     0,     0,     0,     0,   188,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   189,   190,   191,     0,   192,
     193,   104,   105,    15,    16,    17,    18,    19,    20,    21,
      22,   194,   195,   196,     0,     0,   197,   198,   199,     0,
     200,   201,     0,     0,     0,     0,     0,     0,   107,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   202,   485,     0,   110,   633,   863,
     486,     0,     0,     0,   204,   112,   286,   205,   206,   207,
     208,   263,    42,    43,    44,    45,    46,    47,    48,    49,
      50,    51,    52,    53,    54,    55,     0,    56,     0,    57,
      58,    59,    60,    61,    62,    63,    64,    65,    66,    67,
      68,    69,    70,    71,    72,    73,    74,    75,    76,    77,
      78,    79,    80,    81,    82,    83,    84,    85,    86,    87,
       0,     0,   183,     0,    88,   184,    89,   185,   186,     0,
     187,   283,    91,    92,    93,    94,    95,    96,    97,     0,
       0,     0,     0,     0,     0,     0,     0,   188,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   189,   190,   191,
       0,   192,   193,   104,   105,    15,    16,    17,    18,    19,
      20,    21,    22,   194,   195,   196,     0,     0,   197,   198,
     199,     0,   200,   201,     0,     0,     0,     0,     0,     0,
     107,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,   202,   485,     0,   110,
     284,   697,   486,     0,     0,     0,   204,   112,   286,   205,
     206,   207,   208,   263,    42,    43,    44,    45,    46,    47,
      48,    49,    50,    51,    52,    53,    54,    55,     0,    56,
       0,    57,    58,    59,    60,    61,    62,    63,    64,    65,
      66,    67,    68,    69,    70,    71,    72,    73,    74,    75,
      76,    77,    78,    79,    80,    81,    82,    83,    84,    85,
      86,    87,     0,     0,   183,     0,    88,   184,    89,   185,
     186,     0,   187,   283,    91,    92,    93,    94,    95,    96,
      97,     0,     0,     0,     0,     0,     0,     0,     0,   188,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   189,
     190,   191,     0,   192,   193,   104,   105,    15,    16,    17,
      18,    19,    20,    21,    22,   194,   195,   196,     0,     0,
     197,   198,   199,     0,   200,   201,     0,     0,     0,     0,
       0,     0,   107,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   202,   485,
       0,   110,   284,   956,   486,     0,     0,     0,   204,   112,
     286,   205,   206,   207,   208,   263,    42,    43,    44,    45,
      46,    47,    48,    49,    50,    51,    52,    53,    54,    55,
       0,    56,     0,    57,    58,    59,    60,    61,    62,    63,
      64,    65,    66,    67,    68,    69,    70,    71,    72,    73,
      74,    75,    76,    77,    78,    79,    80,    81,    82,    83,
      84,    85,    86,    87,     0,     0,   183,     0,    88,   184,
      89,   185,   186,     0,   187,   283,    91,    92,    93,    94,
      95,    96,    97,     0,     0,     0,     0,     0,     0,     0,
       0,   188,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,   189,   190,   191,     0,   192,   193,   104,   105,    15,
      16,    17,    18,    19,    20,    21,    22,   194,   195,   196,
       0,     0,   197,   198,   199,     0,   200,   201,     0,     0,
       0,     0,     0,     0,   107,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     202,   485,     0,   110,   633,  1050,   486,     0,     0,     0,
     204,   112,   286,   205,   206,   207,   208,   263,    42,    43,
      44,    45,    46,    47,    48,    49,    50,    51,    52,    53,
      54,    55,     0,    56,     0,    57,    58,    59,    60,    61,
      62,    63,    64,    65,    66,    67,    68,    69,    70,    71,
      72,    73,    74,    75,    76,    77,    78,    79,    80,    81,
      82,    83,    84,    85,    86,    87,     0,     0,   183,     0,
      88,   184,    89,   185,   186,     0,   187,   283,    91,    92,
      93,    94,    95,    96,    97,     0,     0,     0,     0,     0,
       0,     0,     0,   188,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,   189,   190,   191,     0,   192,   193,   104,
     105,    15,    16,    17,    18,    19,    20,    21,    22,   194,
     195,   196,     0,     0,   197,   198,   199,     0,   200,   201,
       0,     0,     0,     0,     0,     0,   107,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   202,   485,     0,   110,   284,   285,   486,     0,
       0,     0,   204,   112,   286,   205,   206,   207,   208,   263,
      42,    43,    44,    45,    46,    47,    48,    49,    50,    51,
      52,    53,    54,    55,     0,    56,     0,    57,    58,    59,
      60,    61,    62,    63,    64,    65,    66,    67,    68,    69,
      70,    71,    72,    73,    74,    75,    76,    77,    78,    79,
      80,    81,    82,    83,    84,    85,    86,    87,     0,     0,
     183,     0,    88,   184,    89,   185,   186,     0,   187,   283,
      91,    92,    93,    94,    95,    96,    97,     0,     0,     0,
       0,     0,     0,     0,     0,   188,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   189,   190,   191,     0,   192,
     193,   104,   105,    15,    16,    17,    18,    19,    20,    21,
      22,   194,   195,   196,     0,     0,   197,   198,   199,     0,
     200,   201,     0,     0,     0,     0,     0,     0,   107,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   202,     0,     0,   110,   284,   285,
       0,     0,     0,     0,   204,   112,   286,   205,   206,   207,
     208,   263,    42,    43,    44,    45,    46,    47,    48,    49,
      50,    51,    52,    53,    54,    55,     0,    56,     0,    57,
      58,    59,    60,    61,    62,    63,    64,    65,    66,    67,
      68,    69,    70,    71,    72,    73,    74,    75,    76,    77,
      78,    79,    80,    81,    82,    83,    84,    85,    86,    87,
       0,     0,   183,     0,    88,   184,    89,   185,   186,     0,
     187,   283,    91,    92,    93,    94,    95,    96,    97,     0,
       0,     0,     0,     0,     0,     0,     0,   188,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   189,   190,   191,
       0,   192,   193,   104,   105,    15,    16,    17,    18,    19,
      20,    21,    22,   194,   195,   196,     0,     0,   197,   198,
     199,     0,   200,   201,     0,     0,     0,     0,     0,     0,
     107,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,   202,     0,     0,   110,
     284,   697,     0,     0,     0,     0,   204,   112,   286,   205,
     206,   207,   208,   263,    42,    43,    44,    45,    46,    47,
      48,    49,    50,    51,    52,    53,    54,    55,     0,    56,
       0,    57,    58,    59,    60,    61,    62,    63,    64,    65,
      66,    67,    68,    69,    70,    71,    72,    73,    74,    75,
      76,    77,    78,    79,    80,    81,    82,    83,    84,    85,
      86,    87,     0,     0,   183,     0,    88,   184,    89,   185,
     186,     0,   187,   283,    91,    92,    93,    94,    95,    96,
      97,     0,     0,     0,     0,     0,     0,     0,     0,   188,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   189,
     190,   191,     0,   192,   193,   104,   105,    15,    16,    17,
      18,    19,    20,    21,    22,   194,   195,   196,     0,     0,
     197,   198,   199,     0,   200,   201,     0,     0,     0,     0,
       0,     0,   107,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   202,     0,
       0,   110,   284,   956,     0,     0,     0,     0,   204,   112,
     286,   205,   206,   207,   208,   263,    42,    43,    44,    45,
      46,    47,    48,    49,    50,    51,    52,    53,    54,    55,
       0,    56,     0,    57,    58,    59,    60,    61,    62,    63,
      64,    65,    66,    67,    68,    69,    70,    71,    72,    73,
      74,    75,    76,    77,    78,    79,    80,    81,    82,    83,
      84,    85,    86,    87,     0,     0,   183,     0,    88,   184,
      89,   185,   186,     0,   187,   283,    91,    92,    93,    94,
      95,    96,    97,     0,     0,     0,     0,     0,     0,     0,
       0,   188,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,   189,   190,   191,     0,   192,   193,   104,   105,    15,
      16,    17,    18,    19,    20,    21,    22,   194,   195,   196,
       0,     0,   197,   198,   199,     0,   200,   201,     0,     0,
       0,     0,     0,     0,   107,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     202,     0,     0,   110,   633,  1050,     0,     0,     0,     0,
     204,   112,   286,   205,   206,   207,   208,   263,    42,    43,
      44,    45,    46,    47,    48,    49,    50,    51,    52,    53,
      54,    55,     0,    56,     0,    57,    58,    59,    60,    61,
      62,    63,    64,    65,    66,    67,    68,    69,    70,    71,
      72,    73,    74,    75,    76,    77,    78,    79,    80,    81,
      82,    83,    84,    85,    86,    87,     0,     0,   183,     0,
      88,   184,    89,   185,   186,     0,   187,   283,    91,    92,
      93,    94,    95,    96,    97,     0,     0,     0,     0,     0,
       0,     0,     0,   188,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,   189,   190,   191,     0,   192,   193,   104,
     105,    15,    16,    17,    18,    19,    20,    21,    22,   194,
     195,   196,     0,     0,   197,   198,   199,     0,   200,   201,
       0,     0,     0,     0,     0,     0,   107,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   202,     0,     0,   110,   284,   621,     0,     0,
       0,     0,   204,   112,   286,   205,   206,   207,   208,   263,
      42,    43,    44,    45,    46,    47,    48,    49,    50,    51,
      52,    53,    54,    55,     0,    56,     0,    57,    58,    59,
      60,    61,    62,    63,    64,    65,    66,    67,    68,    69,
      70,    71,    72,    73,    74,    75,    76,    77,    78,    79,
      80,    81,    82,    83,    84,    85,    86,    87,     0,     0,
     183,     0,    88,   184,    89,   185,   186,     0,   187,   283,
      91,    92,    93,    94,    95,    96,    97,     0,     0,     0,
       0,     0,     0,     0,     0,   188,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   189,   190,   191,     0,   192,
     193,   104,   105,    15,    16,    17,    18,    19,    20,    21,
      22,   194,   195,   196,     0,     0,   197,   198,   199,     0,
     200,   201,     0,     0,     0,     0,     0,     0,   107,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   202,     0,     0,   110,   633,   863,
       0,     0,     0,     0,   204,   112,   286,   205,   206,   207,
     208,   263,    42,    43,    44,    45,    46,    47,    48,    49,
      50,    51,    52,    53,    54,    55,     0,    56,     0,    57,
      58,    59,    60,    61,    62,    63,    64,    65,    66,    67,
      68,    69,    70,    71,    72,    73,    74,    75,    76,    77,
      78,    79,    80,    81,    82,    83,    84,    85,    86,    87,
       0,     0,   183,     0,    88,   184,    89,   185,   186,     0,
     187,   283,    91,    92,    93,    94,    95,    96,    97,     0,
       0,     0,     0,     0,     0,     0,     0,   188,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   189,   190,   191,
       0,   192,   193,   104,   105,    15,    16,    17,    18,    19,
      20,    21,    22,   194,   195,   196,     0,     0,   197,   198,
     199,     0,   200,   201,     0,     0,     0,     0,     0,     0,
     107,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,   202,     0,     0,   110,
     633,     0,     0,     0,     0,     0,   204,   112,   838,   205,
     206,   207,   208,   263,    42,    43,    44,    45,    46,    47,
      48,    49,    50,    51,    52,    53,    54,    55,     0,    56,
       0,    57,    58,    59,    60,    61,    62,    63,    64,    65,
      66,    67,    68,    69,    70,    71,    72,    73,    74,    75,
      76,    77,    78,    79,    80,    81,    82,    83,    84,    85,
      86,    87,     0,     0,   183,     0,    88,   184,    89,   185,
     186,     0,   187,   283,    91,    92,    93,    94,    95,    96,
      97,     0,     0,     0,     0,     0,     0,     0,     0,   188,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   189,
     190,   191,     0,   192,   193,   104,   105,    15,    16,    17,
      18,    19,    20,    21,    22,   194,   195,   196,     0,     0,
     197,   198,   199,     0,   200,   201,     0,     0,     0,     0,
       0,     0,   107,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   202,     0,
       0,   110,   997,     0,     0,     0,     0,     0,   204,   112,
     998,   205,   206,   207,   208,   263,    42,    43,    44,    45,
      46,    47,    48,    49,    50,    51,    52,    53,    54,    55,
       0,    56,     0,    57,    58,    59,    60,    61,    62,    63,
      64,    65,    66,    67,    68,    69,    70,    71,    72,    73,
      74,    75,    76,    77,    78,    79,    80,    81,    82,    83,
      84,    85,    86,    87,     0,     0,   183,     0,    88,   184,
      89,   185,   186,     0,   187,   283,    91,    92,    93,    94,
      95,    96,    97,     0,     0,     0,     0,     0,     0,     0,
       0,   188,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,   189,   190,   191,     0,   192,   193,   104,   105,    15,
      16,    17,    18,    19,    20,    21,    22,   194,   195,   196,
       0,     0,   197,   198,   199,     0,   200,   201,     0,     0,
       0,     0,     0,     0,   107,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     202,     0,     0,   110,   633,     0,     0,     0,     0,     0,
     204,   112,   286,   205,   206,   207,   208,   263,    42,    43,
      44,    45,    46,    47,    48,    49,    50,    51,    52,    53,
      54,    55,     0,    56,     0,    57,    58,    59,    60,    61,
      62,    63,    64,    65,    66,    67,    68,    69,    70,    71,
      72,    73,    74,    75,    76,    77,    78,    79,    80,    81,
      82,    83,    84,    85,    86,    87,     0,     0,   183,     0,
      88,   184,    89,   185,   186,     0,   187,   283,    91,    92,
      93,    94,    95,    96,    97,     0,     0,     0,     0,     0,
       0,     0,     0,   188,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,   189,   190,   191,     0,   192,   193,   104,
     105,    15,    16,    17,    18,    19,    20,    21,    22,   194,
     195,   196,     0,     0,   197,   198,   199,     0,   200,   201,
       0,     0,     0,     0,     0,     0,   107,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   202,     0,     0,   110,   203,     0,     0,     0,
       0,     0,   204,   112,   113,   205,   206,   207,   208,  2080,
       0,    -3,    -3,    -3,    -3,    -3,    -3,    -3,    -3,    -3,
      -3,    -3,    -3,    -3,    -3,    -3,    -3,     0,    -3,     0,
      -3,    -3,    -3,    -3,    -3,    -3,    -3,    -3,    -3,    -3,
      -3,    -3,    -3,    -3,    -3,    -3,    -3,    -3,    -3,    -3,
      -3,    -3,    -3,    -3,    -3,    -3,    -3,    -3,    -3,    -3,
      -3,    -3,    -3,     0,    -3,    -3,     0,    -3,     0,     0,
      -3,     0,    -3,    -3,    -3,    -3,    -3,    -3,    -3,    -3,
      -3,     0,     0,     0,    -3,     0,     0,    -3,     0,     0,
       0,     0,    -3,    -3,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,    -3,     0,     0,    -3,    -3,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,    -3,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,    -3,     0,    -3,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,    -3,     0,     0,     0,
      -3,    -3,     0,     0,     0,     0,     0,     0,    -3,    -3,
    2112,     0,    -3,    -3,    -3,    -3,    -3,    -3,    -3,    -3,
      -3,    -3,    -3,    -3,    -3,    -3,    -3,    -3,     0,    -3,
       0,    -3,    -3,    -3,    -3,    -3,    -3,    -3,    -3,    -3,
      -3,    -3,    -3,    -3,    -3,    -3,    -3,    -3,    -3,    -3,
      -3,    -3,    -3,    -3,    -3,    -3,    -3,    -3,    -3,    -3,
      -3,    -3,    -3,    -3,     0,    -3,    -3,     0,    -3,     0,
       0,    -3,     0,    -3,    -3,    -3,    -3,    -3,    -3,    -3,
      -3,    -3,     0,     0,     0,    -3,     0,     0,    -3,     0,
       0,     0,     0,    -3,    -3,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,    -3,     0,     0,    -3,    -3,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,    -3,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,    -3,     0,    -3,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,    -3,     0,  1240,
       0,    -3,    -3,     0,     0,     0,     0,     0,     0,    -3,
      -3,    50,    51,    52,    53,    54,    55,     0,    56,     0,
      57,    58,    59,    60,    61,    62,    63,    64,    65,    66,
      67,    68,    69,    70,    71,    72,    73,    74,    75,    76,
      77,    78,    79,    80,    81,    82,    83,    84,    85,    86,
      87,  -512,  -512,     0,  -512,    88,     0,    89,     0,     0,
    -512,     0,   283,    91,    92,    93,    94,    95,    96,    97,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   104,   105,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,   107,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,  1383,     0,  1240,     0,
     110,   111,     0,     0,     0,     0,     0,     0,   112,   113,
      50,    51,    52,    53,    54,    55,     0,    56,     0,    57,
      58,    59,    60,    61,    62,    63,    64,    65,    66,    67,
      68,    69,    70,    71,    72,    73,    74,    75,    76,    77,
      78,    79,    80,    81,    82,    83,    84,    85,    86,    87,
    -512,  -512,     0,  -512,    88,     0,    89,     0,     0,  -512,
       0,   283,    91,    92,    93,    94,    95,    96,    97,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,   104,   105,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     107,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,  1508,     0,  1240,     0,   110,
     111,     0,     0,     0,     0,     0,     0,   112,   113,    50,
      51,    52,    53,    54,    55,     0,    56,     0,    57,    58,
      59,    60,    61,    62,    63,    64,    65,    66,    67,    68,
      69,    70,    71,    72,    73,    74,    75,    76,    77,    78,
      79,    80,    81,    82,    83,    84,    85,    86,    87,  -512,
    -512,     0,  -512,    88,     0,    89,     0,     0,  -512,     0,
     283,    91,    92,    93,    94,    95,    96,    97,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   104,   105,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   107,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,  1603,     0,  1240,     0,   110,   111,
       0,     0,     0,     0,     0,     0,   112,   113,    50,    51,
      52,    53,    54,    55,     0,    56,     0,    57,    58,    59,
      60,    61,    62,    63,    64,    65,    66,    67,    68,    69,
      70,    71,    72,    73,    74,    75,    76,    77,    78,    79,
      80,    81,    82,    83,    84,    85,    86,    87,  -512,  -512,
       0,  -512,    88,     0,    89,     0,     0,  -512,     0,   283,
      91,    92,    93,    94,    95,    96,    97,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,   104,   105,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   107,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,  1711,     0,  1240,     0,   110,   111,     0,
       0,     0,     0,     0,     0,   112,   113,    50,    51,    52,
      53,    54,    55,     0,    56,     0,    57,    58,    59,    60,
      61,    62,    63,    64,    65,    66,    67,    68,    69,    70,
      71,    72,    73,    74,    75,    76,    77,    78,    79,    80,
      81,    82,    83,    84,    85,    86,    87,  -512,  -512,     0,
    -512,    88,     0,    89,     0,     0,  -512,     0,   283,    91,
      92,    93,    94,    95,    96,    97,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     104,   105,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   107,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,  1853,     0,  1240,     0,   110,   111,     0,     0,
       0,     0,     0,     0,   112,   113,    50,    51,    52,    53,
      54,    55,     0,    56,     0,    57,    58,    59,    60,    61,
      62,    63,    64,    65,    66,    67,    68,    69,    70,    71,
      72,    73,    74,    75,    76,    77,    78,    79,    80,    81,
      82,    83,    84,    85,    86,    87,  -512,  -512,     0,  -512,
      88,     0,    89,     0,     0,  -512,     0,   283,    91,    92,
      93,    94,    95,    96,    97,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   104,
     105,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,   107,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   110,   111,     0,     0,     0,
       0,     0,     0,   112,   113,    50,    51,    52,    53,    54,
      55,     0,    56,     0,    57,    58,    59,    60,    61,    62,
      63,    64,    65,    66,    67,    68,    69,    70,    71,    72,
      73,    74,    75,    76,    77,    78,    79,    80,    81,    82,
      83,    84,    85,    86,    87,     0,     0,     0,     0,    88,
       0,    89,     0,     0,     0,     0,    90,    91,    92,    93,
      94,    95,    96,    97,     0,     0,     0,     0,     0,     0,
       0,     1,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,    12,     0,   104,   105,
      15,    16,    17,    18,    19,    20,    21,    22,     0,     0,
       0,     0,     2,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   107,     0,     3,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,   108,   109,     0,   110,   321,     0,     0,     0,     0,
       0,     0,   112,   113,     0,     0,    50,    51,    52,    53,
      54,    55,     0,    56,   114,    57,    58,    59,    60,    61,
      62,    63,    64,    65,    66,    67,    68,    69,    70,    71,
      72,    73,    74,    75,    76,    77,    78,    79,    80,    81,
      82,    83,    84,    85,    86,    87,     0,     0,     0,     0,
      88,     0,    89,     0,     0,     0,     0,    90,    91,    92,
      93,    94,    95,    96,    97,     0,     0,     0,     0,     0,
       0,     0,     1,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,    12,     0,   104,
     105,    15,    16,    17,    18,    19,    20,    21,    22,     0,
       0,     0,     0,     2,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,   107,     0,     3,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   108,   109,     0,   110,     0,     0,     0,     0,
       0,     0,     0,   112,   113,     0,     0,    50,    51,    52,
      53,    54,    55,     0,    56,   114,    57,    58,    59,    60,
      61,    62,    63,    64,    65,    66,    67,    68,    69,    70,
      71,    72,    73,    74,    75,    76,    77,    78,    79,    80,
      81,    82,    83,    84,    85,    86,    87,     0,     0,     0,
       0,    88,     0,    89,     0,     0,     0,     0,    90,    91,
      92,    93,    94,    95,    96,    97,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,    12,     0,
     104,   105,    15,    16,    17,    18,    19,    20,    21,    22,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   107,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,   108,   109,     0,   110,   111,     0,     0,
       0,  -857,     0,     0,   112,   113,     0,     0,    50,    51,
      52,    53,    54,    55,     0,    56,   114,    57,    58,    59,
      60,    61,    62,    63,    64,    65,    66,    67,    68,    69,
      70,    71,    72,    73,    74,    75,    76,    77,    78,    79,
      80,    81,    82,    83,    84,    85,    86,    87,     0,     0,
       0,     0,    88,     0,    89,     0,     0,     0,     0,    90,
      91,    92,    93,    94,    95,    96,    97,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,    12,
       0,   104,   105,    15,    16,    17,    18,    19,    20,    21,
      22,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   107,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   108,   109,     0,   110,   111,     0,
       0,     0,     0,     0,     0,   112,   113,     0,     0,    50,
      51,    52,    53,    54,     0,     0,    56,   114,    57,    58,
      59,    60,    61,    62,    63,    64,    65,    66,    67,    68,
      69,    70,    71,    72,    73,    74,    75,    76,    77,    78,
      79,    80,    81,    82,    83,    84,    85,    86,    87,  -513,
    -513,     0,  -513,    88,     0,    89,     0,     0,  -513,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
      12,     0,   104,   105,    15,    16,    17,    18,    19,    20,
      21,    22,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   107,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   108,   109,     0,   110,   698,
       0,     0,     0,     0,     0,     0,   112,   113,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   114,    40,
     263,    42,    43,    44,    45,    46,    47,    48,    49,    50,
      51,    52,    53,    54,    55,     0,    56,     0,    57,    58,
      59,    60,    61,    62,    63,    64,    65,    66,    67,    68,
      69,    70,    71,    72,    73,    74,    75,    76,    77,    78,
      79,    80,    81,    82,    83,    84,    85,    86,    87,     0,
       0,     0,     0,    88,     0,    89,     0,     0,     0,     0,
      90,    91,    92,    93,    94,    95,    96,    97,    98,     0,
       0,     0,    99,     0,     0,     0,     0,     0,     0,     0,
    -432,  -432,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   102,
       0,     0,   104,   105,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   107,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,  -432,     0,     0,     0,   110,   111,
       0,     0,     0,     0,     0,     0,   112,   113,    40,   263,
      42,    43,    44,    45,    46,    47,    48,    49,    50,    51,
      52,    53,    54,    55,     0,    56,     0,    57,    58,    59,
      60,    61,    62,    63,    64,    65,    66,    67,    68,    69,
      70,    71,    72,    73,    74,    75,    76,    77,    78,    79,
      80,    81,    82,    83,    84,    85,    86,    87,     0,     0,
       0,     0,    88,     0,    89,     0,     0,     0,     0,    90,
      91,    92,    93,    94,    95,    96,    97,    98,     0,     0,
       0,    99,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   102,     0,
       0,   104,   105,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   107,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   110,   111,     0,
    1752,     0,  1753,     0,     0,   112,   113,  1754,     0,     0,
      50,    51,    52,    53,    54,    55,     0,    56,     0,    57,
      58,    59,    60,    61,    62,    63,    64,    65,    66,    67,
      68,    69,    70,    71,    72,    73,    74,    75,    76,    77,
      78,    79,    80,    81,    82,    83,    84,    85,    86,    87,
       0,     0,     0,     0,    88,     0,    89,     0,     0,     0,
       0,    90,    91,    92,    93,    94,    95,    96,    97,     0,
       0,     0,     0,     0,     0,     0,     0,  1755,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     102,     0,     0,   104,   105,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     107,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   110,
     854,     0,     0,     0,     0,     0,     0,   112,   113,   383,
     263,    42,    43,    44,    45,    46,    47,    48,    49,    50,
      51,    52,    53,    54,     0,     0,    56,     0,    57,    58,
      59,    60,    61,    62,    63,    64,    65,    66,    67,    68,
      69,    70,    71,    72,    73,    74,    75,    76,    77,    78,
      79,    80,    81,    82,    83,    84,    85,    86,    87,  -513,
    -513,     0,  -513,    88,     0,    89,     0,     0,  -513,     0,
       0,   263,    42,    43,    44,    45,    46,    47,    48,    49,
      50,    51,    52,    53,    54,    55,     0,    56,     0,    57,
      58,    59,    60,    61,    62,    63,    64,    65,    66,    67,
      68,    69,    70,    71,    72,    73,    74,    75,    76,    77,
      78,    79,    80,    81,    82,    83,    84,    85,    86,    87,
       0,     0,   104,   105,    88,     0,    89,     0,     0,     0,
       0,   283,    91,    92,    93,    94,    95,    96,    97,     0,
       0,     0,     0,     0,     0,     0,     1,     0,     0,   107,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   110,   384,
       0,     0,     0,   104,   105,     0,   112,   113,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     2,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     107,     0,     3,   822,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,   873,     0,  -714,   110,
     750,     0,     0,     0,     0,     0,     0,   112,   113,   263,
      42,    43,    44,    45,    46,    47,    48,    49,    50,    51,
      52,    53,    54,    55,     0,    56,     0,    57,    58,    59,
      60,    61,    62,    63,    64,    65,    66,    67,    68,    69,
      70,    71,    72,    73,    74,    75,    76,    77,    78,    79,
      80,    81,    82,    83,    84,    85,    86,    87,     0,     0,
       0,     0,    88,     0,    89,     0,     0,     0,     0,   283,
      91,    92,    93,    94,    95,    96,    97,     0,     0,     0,
       0,     0,     0,     0,     1,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,   104,   105,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     2,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   107,     0,
       3,   822,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   957,     0,  -714,   110,   647,     0,
       0,     0,     0,     0,     0,   112,   113,   263,    42,    43,
      44,    45,    46,    47,    48,    49,    50,    51,    52,    53,
      54,    55,     0,    56,     0,    57,    58,    59,    60,    61,
      62,    63,    64,    65,    66,    67,    68,    69,    70,    71,
      72,    73,    74,    75,    76,    77,    78,    79,    80,    81,
      82,    83,    84,    85,    86,    87,     0,     0,     0,     0,
      88,     0,    89,     0,     0,     0,     0,   283,    91,    92,
      93,    94,    95,    96,    97,     0,     0,    50,    51,    52,
      53,    54,    55,     0,    56,     0,    57,    58,    59,    60,
      61,    62,    63,    64,    65,    66,    67,    68,    69,    70,
      71,    72,    73,    74,    75,    76,    77,    78,    79,    80,
      81,    82,    83,    84,    85,    86,    87,     0,     0,   104,
     105,    88,     0,    89,     0,     0,     0,     0,   283,    91,
      92,    93,    94,    95,    96,    97,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,   107,     0,     0,  1283,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,  -724,   110,   783,     0,     0,     0,
     104,   105,     0,   112,   113,   263,    42,    43,    44,    45,
      46,    47,    48,    49,    50,    51,    52,    53,    54,    55,
       0,    56,     0,    57,    58,    59,    60,    61,    62,    63,
      64,    65,    66,    67,    68,    69,    70,    71,    72,    73,
      74,    75,    76,    77,    78,    79,    80,    81,    82,    83,
      84,    85,    86,    87,     0,     0,   110,     0,    88,     0,
      89,     0,     0,     0,     0,   283,    91,    92,    93,    94,
      95,    96,    97,     0,     0,    50,    51,    52,    53,    54,
      55,     0,    56,     0,    57,    58,    59,    60,    61,    62,
      63,    64,    65,    66,    67,    68,    69,    70,    71,    72,
      73,    74,    75,    76,    77,    78,    79,    80,    81,    82,
      83,    84,    85,    86,    87,     0,     0,   104,   105,    88,
       0,    89,     0,     0,     0,     0,    90,    91,    92,    93,
      94,    95,    96,    97,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   107,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   571,   110,   572,     0,     0,     0,   104,   105,
       0,   112,   113,   263,    42,    43,    44,    45,    46,    47,
      48,    49,    50,    51,    52,    53,    54,    55,     0,    56,
       0,    57,    58,    59,    60,    61,    62,    63,    64,    65,
      66,    67,    68,    69,    70,    71,    72,    73,    74,    75,
      76,    77,    78,    79,    80,    81,    82,    83,    84,    85,
      86,    87,     0,     0,   110,     0,    88,     0,    89,     0,
       0,     0,     0,   283,    91,    92,    93,    94,    95,    96,
      97,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   104,   105,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   107,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,   110,   783,   784,     0,     0,     0,     0,     0,   112,
     113,   263,    42,    43,    44,    45,    46,    47,    48,    49,
      50,    51,    52,    53,    54,    55,     0,    56,     0,    57,
      58,    59,    60,    61,    62,    63,    64,    65,    66,    67,
      68,    69,    70,    71,    72,    73,    74,    75,    76,    77,
      78,    79,    80,    81,    82,    83,    84,    85,    86,    87,
       0,     0,     0,     0,    88,     0,    89,     0,     0,     0,
       0,   283,    91,    92,    93,    94,    95,    96,    97,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,   104,   105,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     107,     0,     0,  1715,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   110,
     783,     0,     0,     0,     0,     0,     0,   112,   113,   263,
      42,    43,    44,    45,    46,    47,    48,    49,    50,    51,
      52,    53,    54,    55,     0,    56,     0,    57,    58,    59,
      60,    61,    62,    63,    64,    65,    66,    67,    68,    69,
      70,    71,    72,    73,    74,    75,    76,    77,    78,    79,
      80,    81,    82,    83,    84,    85,    86,    87,     0,     0,
       0,     0,    88,     0,    89,     0,     0,     0,     0,   283,
      91,    92,    93,    94,    95,    96,    97,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,   104,   105,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   107,     0,
       0,  1717,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   110,   783,     0,
       0,     0,     0,     0,     0,   112,   113,   263,    42,    43,
      44,    45,    46,    47,    48,    49,    50,    51,    52,    53,
      54,    55,     0,    56,     0,    57,    58,    59,    60,    61,
      62,    63,    64,    65,    66,    67,    68,    69,    70,    71,
      72,    73,    74,    75,    76,    77,    78,    79,    80,    81,
      82,    83,    84,    85,    86,    87,     0,     0,     0,     0,
      88,     0,    89,     0,     0,     0,     0,   283,    91,    92,
      93,    94,    95,    96,    97,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   104,
     105,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,   107,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   110,   670,     0,     0,     0,
       0,     0,     0,   112,   113,   263,    42,    43,    44,    45,
      46,    47,    48,    49,    50,    51,    52,    53,    54,    55,
       0,    56,     0,    57,    58,    59,    60,    61,    62,    63,
      64,    65,    66,    67,    68,    69,    70,    71,    72,    73,
      74,    75,    76,    77,    78,    79,    80,    81,    82,    83,
      84,    85,    86,    87,     0,     0,     0,     0,    88,     0,
      89,     0,     0,     0,     0,   283,    91,    92,    93,    94,
      95,    96,    97,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   104,   105,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   107,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,   110,   783,     0,     0,     0,     0,     0,
       0,   112,   113,   263,    42,    43,    44,    45,    46,    47,
      48,    49,    50,    51,    52,    53,    54,    55,     0,    56,
       0,    57,    58,    59,    60,    61,    62,    63,    64,    65,
      66,    67,    68,    69,    70,    71,    72,    73,    74,    75,
      76,    77,    78,    79,    80,    81,    82,    83,    84,    85,
      86,    87,     0,     0,     0,     0,    88,     0,    89,     0,
       0,     0,     0,   283,    91,    92,    93,    94,    95,    96,
      97,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   104,   105,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   107,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,   110,   572,     0,     0,     0,     0,     0,     0,   112,
     113,   263,    42,    43,    44,    45,    46,    47,    48,    49,
      50,    51,    52,    53,    54,     0,     0,    56,     0,    57,
      58,    59,    60,    61,    62,    63,    64,    65,    66,    67,
      68,    69,    70,    71,    72,    73,    74,    75,    76,    77,
      78,    79,    80,    81,    82,    83,    84,    85,    86,    87,
    -513,  -513,     0,  -513,    88,     0,    89,     0,     0,  -513,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,  1649,     0,   104,   105,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     107,     0,     0,     0,     0,     0,     0,     0,   183,     0,
       0,   184,     0,   185,   186,     0,   187,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   110,
     384,  1444,     0,   188,  1446,     0,  1447,   112,   113,  1448,
    1449,  1450,  1451,  1452,  1453,  1454,     0,  1455,  1456,  1457,
    1458,     0,     0,  1459,  1460,  1461,  1462,  1463,  1464,  1465,
       0,  1466,     0,   189,   190,   191,     0,   709,   193,  1467,
    1468,    15,    16,    17,    18,    19,    20,    21,    22,   194,
     195,   196,  1469,     0,   197,   198,   199,     0,   200,   201,
       0,     0,     0,     0,     0,     0,   107,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,  1470,     0,     0,   110,   203,     0,     0,     0,
     240,     0,   204,   112,   113,   205,   206,   207,   208,     0,
       0,     0,     0,     0,     0,     0,     0,  -201,   432,   263,
      42,    43,    44,    45,    46,    47,    48,    49,    50,    51,
      52,    53,    54,    55,     0,    56,     0,    57,    58,    59,
      60,    61,    62,    63,    64,    65,    66,    67,    68,    69,
      70,    71,    72,    73,    74,    75,    76,    77,    78,    79,
      80,    81,    82,    83,    84,    85,    86,    87,     0,     0,
       0,     0,    88,     0,    89,     0,     0,     0,     0,    90,
      91,    92,    93,    94,    95,    96,    97,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,  -435,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,   104,   105,     0,   432,   263,    42,    43,    44,    45,
      46,    47,    48,    49,    50,    51,    52,    53,    54,    55,
       0,    56,     0,    57,    58,    59,    60,    61,    62,    63,
      64,    65,    66,    67,    68,    69,    70,    71,    72,    73,
      74,    75,    76,    77,    78,    79,    80,    81,    82,    83,
      84,    85,    86,    87,     0,     0,     0,   110,    88,     0,
      89,     0,  -435,     0,     0,    90,    91,    92,    93,    94,
      95,    96,    97,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,  -436,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   104,   105,     0,
     432,   263,    42,    43,    44,    45,    46,    47,    48,    49,
      50,    51,    52,    53,    54,    55,     0,    56,     0,    57,
      58,    59,    60,    61,    62,    63,    64,    65,    66,    67,
      68,    69,    70,    71,    72,    73,    74,    75,    76,    77,
      78,    79,    80,    81,    82,    83,    84,    85,    86,    87,
       0,     0,     0,   110,    88,     0,    89,     0,  -436,     0,
       0,    90,    91,    92,    93,    94,    95,    96,    97,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,   104,   105,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   110,
       0,     0,     0,     0,  -435,    50,    51,    52,    53,    54,
      55,   467,    56,   468,    57,    58,    59,    60,    61,    62,
      63,    64,    65,    66,    67,    68,    69,    70,    71,    72,
      73,    74,    75,    76,    77,    78,    79,    80,    81,    82,
      83,    84,    85,    86,    87,     0,     0,   183,     0,    88,
     184,    89,   185,   186,     0,   187,    90,    91,    92,    93,
      94,    95,    96,    97,     0,     0,     0,     0,     0,     0,
       0,     0,   188,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   469,     0,     0,     0,     0,  1458,
       0,  -364,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   189,   190,   191,     0,   192,   193,   104,   105,
      15,    16,    17,    18,    19,    20,    21,    22,   194,   195,
     196,     0,     0,   197,   198,   199,     0,   200,   201,     0,
       0,     0,     0,     0,     0,   107,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,  1470,     0,     0,   110,   470,     0,     0,     0,   240,
       0,   204,   112,   113,   471,   472,   207,   208,    50,    51,
      52,    53,    54,    55,   467,    56,   468,    57,    58,    59,
      60,    61,    62,    63,    64,    65,    66,    67,    68,    69,
      70,    71,    72,    73,    74,    75,    76,    77,    78,    79,
      80,    81,    82,    83,    84,    85,    86,    87,     0,     0,
     183,     0,    88,   184,    89,   185,   186,     0,   187,    90,
      91,    92,    93,    94,    95,    96,    97,     0,     0,     0,
       0,     0,     0,     0,     0,   188,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   469,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   189,   190,   191,     0,   192,
     193,   104,   105,    15,    16,    17,    18,    19,    20,    21,
      22,   194,   195,   196,     0,     0,   197,   198,   199,     0,
     200,   201,     0,     0,     0,     0,     0,     0,   107,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   202,     0,     0,   110,   470,     0,
       0,     0,   240,     0,   204,   112,   113,   471,   472,   207,
     208,    50,    51,    52,    53,    54,    55,     0,    56,     0,
      57,    58,    59,    60,    61,    62,    63,    64,    65,    66,
      67,    68,    69,    70,    71,    72,    73,    74,    75,    76,
      77,    78,    79,    80,    81,    82,    83,    84,    85,    86,
      87,     0,     0,   183,     0,    88,   184,    89,   185,   186,
       0,   187,    90,    91,    92,    93,    94,    95,    96,    97,
       0,     0,     0,     0,     0,     0,     0,     1,   188,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   189,   190,
     191,     0,   192,   193,   104,   105,    15,    16,    17,    18,
      19,    20,    21,    22,   194,   195,   196,     0,     2,   197,
     198,   199,     0,   200,   201,     0,     0,     0,     0,     0,
       0,   107,     0,     3,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   202,     0,   597,
     110,   598,     0,     0,     0,     0,     0,   204,   112,   113,
     205,   206,   207,   208,    50,    51,    52,    53,    54,    55,
       0,    56,     0,    57,    58,    59,    60,    61,    62,    63,
      64,    65,    66,    67,    68,    69,    70,    71,    72,    73,
      74,    75,    76,    77,    78,    79,    80,    81,    82,    83,
      84,    85,    86,    87,     0,     0,   183,     0,    88,   184,
      89,   185,   186,     0,   187,    90,    91,    92,    93,    94,
      95,    96,    97,     0,     0,     0,     0,     0,     0,     0,
       1,   188,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,   189,   190,   191,     0,   192,   193,   104,   105,    15,
      16,    17,    18,    19,    20,    21,    22,   194,   195,   196,
       0,     2,   197,   198,   199,     0,   200,   201,     0,     0,
       0,     0,     0,     0,   107,     0,     3,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     202,     0,     0,   110,   598,     0,     0,     0,   240,     0,
     204,   112,   113,   205,   206,   207,   208,    50,    51,    52,
      53,    54,    55,     0,    56,     0,    57,    58,    59,    60,
      61,    62,    63,    64,    65,    66,    67,    68,    69,    70,
      71,    72,    73,    74,    75,    76,    77,    78,    79,    80,
      81,    82,    83,    84,    85,    86,    87,     0,     0,   183,
       0,    88,   184,    89,   185,   186,     0,   187,   283,    91,
      92,    93,    94,    95,    96,    97,     0,     0,     0,     0,
       0,     0,     0,     1,   188,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   189,   190,   191,     0,   192,   193,
     104,   105,    15,    16,    17,    18,    19,    20,    21,    22,
     194,   195,   196,     0,     2,   197,   198,   199,     0,   200,
     201,     0,     0,     0,     0,     0,     0,   107,     0,     3,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,   202,     0,     0,   110,   633,     0,     0,
       0,     0,     0,   204,   112,   113,   205,   206,   207,   208,
      50,    51,    52,    53,    54,    55,     0,    56,     0,    57,
      58,    59,    60,    61,    62,    63,    64,    65,    66,    67,
      68,    69,    70,    71,    72,    73,    74,    75,    76,    77,
      78,    79,    80,    81,    82,    83,    84,    85,    86,    87,
       0,     0,   183,     0,    88,   184,    89,   185,   186,     0,
     187,    90,    91,    92,    93,    94,    95,    96,    97,     0,
       0,     0,     0,     0,     0,     0,     1,   188,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   189,   190,   191,
       0,   192,   193,   104,   105,    15,    16,    17,    18,    19,
      20,    21,    22,   194,   195,   196,     0,     2,   197,   198,
     199,     0,   200,   201,     0,     0,     0,     0,     0,     0,
     107,     0,     3,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,   202,     0,     0,   110,
     598,     0,     0,     0,     0,     0,   204,   112,   113,   205,
     206,   207,   208,    50,    51,    52,    53,    54,    55,     0,
      56,     0,    57,    58,    59,    60,    61,    62,    63,    64,
      65,    66,    67,    68,    69,    70,    71,    72,    73,    74,
      75,    76,    77,    78,    79,    80,    81,    82,    83,    84,
      85,    86,    87,     0,     0,   183,     0,    88,   184,    89,
     185,   186,     0,   187,    90,    91,    92,    93,    94,    95,
      96,    97,     0,     0,     0,     0,     0,     0,     0,     0,
     188,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     189,   190,   191,     0,   192,   193,   104,   105,    15,    16,
      17,    18,    19,    20,    21,    22,   194,   195,   196,     0,
       0,   197,   198,   199,     0,   200,   201,     0,     0,     0,
       0,     0,     0,   107,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   202,
       0,     0,   110,   470,     0,     0,     0,   240,     0,   204,
     112,   113,   205,   206,   207,   208,    50,    51,    52,    53,
      54,    55,     0,    56,     0,    57,    58,    59,    60,    61,
      62,    63,    64,    65,    66,    67,    68,    69,    70,    71,
      72,    73,    74,    75,    76,    77,    78,    79,    80,    81,
      82,    83,    84,    85,    86,    87,     0,     0,   183,     0,
      88,   184,    89,   185,   186,     0,   187,    90,    91,    92,
      93,    94,    95,    96,    97,     0,     0,     0,     0,     0,
       0,     0,     0,   188,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,   189,   190,   191,     0,   192,   193,   104,
     105,    15,    16,    17,    18,    19,    20,    21,    22,   194,
     195,   196,     0,     0,   197,   198,   199,     0,   200,   201,
       0,     0,     0,     0,     0,     0,   107,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   202,     0,     0,   110,   598,     0,     0,     0,
     240,     0,   204,   112,   113,   205,   206,   207,   208,    50,
      51,    52,    53,    54,    55,     0,    56,     0,    57,    58,
      59,    60,    61,    62,    63,    64,    65,    66,    67,    68,
      69,    70,    71,    72,    73,    74,    75,    76,    77,    78,
      79,    80,    81,    82,    83,    84,    85,    86,    87,     0,
       0,   183,     0,    88,   184,    89,   185,   186,     0,   187,
     283,    91,    92,    93,    94,    95,    96,    97,     0,     0,
       0,     0,     0,     0,     0,     0,   188,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,   189,   190,   191,     0,
     192,   193,   104,   105,    15,    16,    17,    18,    19,    20,
      21,    22,   194,   195,   196,     0,     0,   197,   198,   199,
       0,   200,   201,     0,     0,     0,     0,     0,     0,   107,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   202,     0,     0,   110,   203,
       0,     0,     0,     0,     0,   204,   112,   113,   205,   206,
     207,   208,    50,    51,    52,    53,    54,    55,     0,    56,
       0,    57,    58,    59,    60,    61,    62,    63,    64,    65,
      66,    67,    68,    69,    70,    71,    72,    73,    74,    75,
      76,    77,    78,    79,    80,    81,    82,    83,    84,    85,
      86,    87,     0,     0,   183,     0,    88,   184,    89,   185,
     186,     0,   187,   283,    91,    92,    93,    94,    95,    96,
      97,     0,     0,     0,     0,     0,     0,     0,     0,   188,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   189,
     190,   191,     0,   192,   193,   104,   105,    15,    16,    17,
      18,    19,    20,    21,    22,   194,   195,   196,     0,     0,
     197,   198,   199,     0,   200,   201,     0,     0,     0,     0,
       0,     0,   107,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   202,     0,
       0,   110,   633,     0,     0,     0,     0,     0,   204,   112,
     113,   205,   206,   207,   208,   263,    42,    43,    44,    45,
      46,    47,    48,    49,    50,    51,    52,    53,    54,     0,
       0,    56,     0,    57,    58,    59,    60,    61,    62,    63,
      64,    65,    66,    67,    68,    69,    70,    71,    72,    73,
      74,    75,    76,    77,    78,    79,    80,    81,    82,    83,
      84,    85,    86,    87,     0,     0,     0,     0,    88,     0,
      89,    50,    51,    52,    53,    54,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,   183,     0,     0,   184,     0,   185,   186,
       0,   187,     0,     0,     0,   458,     0,   459,   460,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   188,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   189,   190,
     191,     0,   192,   193,   104,   105,    15,    16,    17,    18,
      19,    20,    21,    22,   194,   195,   196,   -19,     0,   197,
     198,   199,     0,   200,   201,     0,     0,     0,     0,     0,
       0,   107,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,  1792,  1793,     0,     0,
    1794,  1795,     0,     0,     0,     0,     0,   202,  2003,     0,
     110,   203,     0,     0,     0,     0,     0,   204,   112,   113,
     205,   206,   207,   208,   383,   263,    42,    43,    44,    45,
      46,    47,    48,    49,    50,    51,    52,    53,    54,     0,
       0,    56,     0,    57,    58,    59,    60,    61,    62,    63,
      64,    65,    66,    67,    68,    69,    70,    71,    72,    73,
      74,    75,    76,    77,    78,    79,    80,    81,    82,    83,
      84,    85,    86,    87,  -513,  -513,     0,  -513,    88,     0,
      89,     0,     0,  -513,     0,     0,   263,    42,    43,    44,
      45,    46,    47,    48,    49,    50,    51,    52,    53,    54,
      55,     0,    56,     0,    57,    58,    59,    60,    61,    62,
      63,    64,    65,    66,    67,    68,    69,    70,    71,    72,
      73,    74,    75,    76,    77,    78,    79,    80,    81,    82,
      83,    84,    85,    86,    87,     0,     0,   104,   105,    88,
       0,    89,     0,     0,     0,     0,   283,    91,    92,    93,
      94,    95,    96,    97,     0,     0,     0,     0,     0,     0,
       0,     1,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,   110,     0,     0,    12,     0,   104,   105,
      15,    16,    17,    18,    19,    20,    21,    22,     0,     0,
       0,     0,     2,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     3,   822,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,  -714,   110,    50,    51,    52,    53,    54,
      55,     0,    56,     0,    57,    58,    59,    60,    61,    62,
      63,    64,    65,    66,    67,    68,    69,    70,    71,    72,
      73,    74,    75,    76,    77,    78,    79,    80,    81,    82,
      83,    84,    85,    86,    87,     0,     0,     0,     0,    88,
       0,    89,     0,     0,     0,     0,   283,    91,    92,    93,
      94,    95,    96,    97,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,    12,     0,   625,   105,
      15,    16,    17,    18,    19,    20,    21,    22,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   107,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,   992,     0,     0,   110,   690,     0,     0,     0,     0,
       0,     0,   112,   113,   263,    42,    43,    44,    45,    46,
      47,    48,    49,    50,    51,    52,    53,    54,    55,     0,
      56,     0,    57,    58,    59,    60,    61,    62,    63,    64,
      65,    66,    67,    68,    69,    70,    71,    72,    73,    74,
      75,    76,    77,    78,    79,    80,    81,    82,    83,    84,
      85,    86,    87,     0,     0,     0,     0,    88,     0,    89,
       0,     0,     0,     0,   283,    91,    92,    93,    94,    95,
      96,    97,     0,     0,     0,     0,     0,     0,     0,     1,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,   104,   105,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       2,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     3,   822,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,  -714,   110,    50,    51,    52,    53,    54,    55,     0,
      56,     0,    57,    58,    59,    60,    61,    62,    63,    64,
      65,    66,    67,    68,    69,    70,    71,    72,    73,    74,
      75,    76,    77,    78,    79,    80,    81,    82,    83,    84,
      85,    86,    87,     0,     0,     0,     0,    88,     0,    89,
       0,     0,     0,     0,    90,    91,    92,    93,    94,    95,
      96,    97,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,    12,     0,   625,   105,    15,    16,
      17,    18,    19,    20,    21,    22,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,   107,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   110,   626,     0,     0,     0,     0,     0,     0,
     112,   113,   263,    42,    43,    44,    45,    46,    47,    48,
      49,    50,    51,    52,    53,    54,    55,     0,    56,     0,
      57,    58,    59,    60,    61,    62,    63,    64,    65,    66,
      67,    68,    69,    70,    71,    72,    73,    74,    75,    76,
      77,    78,    79,    80,    81,    82,    83,    84,    85,    86,
      87,     0,     0,     0,     0,    88,     0,    89,     0,     0,
       0,     0,   283,    91,    92,    93,    94,    95,    96,    97,
       0,     0,     0,     0,     0,     0,     0,     1,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   104,   105,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     2,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     3,     0,     0,     0,     0,     0,     0,
       0,     0,     0,   263,    42,    43,    44,    45,    46,    47,
      48,    49,    50,    51,    52,    53,    54,    55,     0,    56,
     110,    57,    58,    59,    60,    61,    62,    63,    64,    65,
      66,    67,    68,    69,    70,    71,    72,    73,    74,    75,
      76,    77,    78,    79,    80,    81,    82,    83,    84,    85,
      86,    87,     0,     0,     0,     0,    88,     0,    89,     0,
       0,     0,     0,   283,    91,    92,    93,    94,    95,    96,
      97,     0,     0,    50,    51,    52,    53,    54,    55,     0,
      56,     0,    57,    58,    59,    60,    61,    62,    63,    64,
      65,    66,    67,    68,    69,    70,    71,    72,    73,    74,
      75,    76,    77,    78,    79,    80,    81,    82,    83,    84,
      85,    86,    87,     0,     0,   104,   105,    88,     0,    89,
       0,     0,     0,     0,    90,    91,    92,    93,    94,    95,
      96,    97,     0,     0,     0,     0,     0,     0,     0,     1,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,   110,     0,     0,     0,     0,   104,   105,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       2,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,   107,     0,     3,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   110,   321,     0,     0,     0,     0,     0,     0,
     112,   113,    50,    51,    52,    53,    54,    55,     0,    56,
       0,    57,    58,    59,    60,    61,    62,    63,    64,    65,
      66,    67,    68,    69,    70,    71,    72,    73,    74,    75,
      76,    77,    78,    79,    80,    81,    82,    83,    84,    85,
      86,    87,     0,     0,     0,     0,    88,     0,    89,     0,
       0,     0,     0,   283,    91,    92,    93,    94,    95,    96,
      97,     0,     0,     0,     0,     0,     0,     0,     1,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   104,   105,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     2,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   107,     0,     3,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,   110,   572,     0,     0,     0,     0,     0,     0,   112,
     113,    50,    51,    52,    53,    54,    55,     0,    56,     0,
      57,    58,    59,    60,    61,    62,    63,    64,    65,    66,
      67,    68,    69,    70,    71,    72,    73,    74,    75,    76,
      77,    78,    79,    80,    81,    82,    83,    84,    85,    86,
      87,     0,     0,     0,     0,    88,     0,    89,     0,     0,
       0,     0,    90,    91,    92,    93,    94,    95,    96,    97,
       0,     0,     0,     0,     0,     0,     0,     1,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   104,   105,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     2,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,   107,     0,     3,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     110,   854,     0,     0,     0,     0,     0,     0,   112,   113,
      50,    51,    52,    53,    54,    55,     0,    56,     0,    57,
      58,    59,    60,    61,    62,    63,    64,    65,    66,    67,
      68,    69,    70,    71,    72,    73,    74,    75,    76,    77,
      78,    79,    80,    81,    82,    83,    84,    85,    86,    87,
       0,     0,     0,     0,    88,     0,    89,     0,     0,     0,
       0,    90,    91,    92,    93,    94,    95,    96,    97,     0,
       0,    50,    51,    52,    53,    54,    55,     0,    56,     0,
      57,    58,    59,    60,    61,    62,    63,    64,    65,    66,
      67,    68,    69,    70,    71,    72,    73,    74,    75,    76,
      77,    78,    79,    80,    81,    82,    83,    84,    85,    86,
      87,     0,     0,   104,   105,    88,     0,    89,     0,     0,
       0,     0,    90,    91,    92,    93,    94,    95,    96,    97,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     107,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   859,   110,
     854,     0,     0,     0,   104,   105,     0,   112,   113,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,   107,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   992,     0,     0,
     110,   626,     0,     0,     0,     0,     0,     0,   112,   113,
      50,    51,    52,    53,    54,    55,     0,    56,     0,    57,
      58,    59,    60,    61,    62,    63,    64,    65,    66,    67,
      68,    69,    70,    71,    72,    73,    74,    75,    76,    77,
      78,    79,    80,    81,    82,    83,    84,    85,    86,    87,
       0,     0,     0,     0,    88,     0,    89,     0,     0,     0,
       0,   283,    91,    92,    93,    94,    95,    96,    97,     0,
       0,    50,    51,    52,    53,    54,    55,     0,    56,     0,
      57,    58,    59,    60,    61,    62,    63,    64,    65,    66,
      67,    68,    69,    70,    71,    72,    73,    74,    75,    76,
      77,    78,    79,    80,    81,    82,    83,    84,    85,    86,
      87,     0,     0,   104,   105,    88,     0,    89,     0,     0,
       0,     0,    90,    91,    92,    93,    94,    95,    96,    97,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     107,     0,     0,  1402,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,   992,     0,     0,   110,
     690,     0,     0,     0,   104,   105,     0,   112,   113,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,   107,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     110,   854,     0,     0,     0,     0,     0,     0,   112,   113,
      50,    51,    52,    53,    54,    55,     0,    56,     0,    57,
      58,    59,    60,    61,    62,    63,    64,    65,    66,    67,
      68,    69,    70,    71,    72,    73,    74,    75,    76,    77,
      78,    79,    80,    81,    82,    83,    84,    85,    86,    87,
       0,     0,     0,     0,    88,     0,    89,     0,     0,     0,
       0,    90,    91,    92,    93,    94,    95,    96,    97,     0,
       0,    50,    51,    52,    53,    54,    55,     0,    56,     0,
      57,    58,    59,    60,    61,    62,    63,    64,    65,    66,
      67,    68,    69,    70,    71,    72,    73,    74,    75,    76,
      77,    78,    79,    80,    81,    82,    83,    84,    85,    86,
      87,     0,     0,   104,   105,    88,     0,    89,     0,     0,
       0,     0,    90,    91,    92,    93,    94,    95,    96,    97,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     107,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   110,
     439,     0,     0,     0,   104,   105,     0,   112,   113,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,   107,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     110,   111,     0,     0,     0,     0,     0,     0,   112,   113,
      50,    51,    52,    53,    54,    55,     0,    56,     0,    57,
      58,    59,    60,    61,    62,    63,    64,    65,    66,    67,
      68,    69,    70,    71,    72,    73,    74,    75,    76,    77,
      78,    79,    80,    81,    82,    83,    84,    85,    86,    87,
       0,     0,     0,     0,    88,     0,    89,     0,     0,     0,
       0,   283,    91,    92,    93,    94,    95,    96,    97,     0,
       0,    50,    51,    52,    53,    54,    55,     0,    56,     0,
      57,    58,    59,    60,    61,    62,    63,    64,    65,    66,
      67,    68,    69,    70,    71,    72,    73,    74,    75,    76,
      77,    78,    79,    80,    81,    82,    83,    84,    85,    86,
      87,     0,     0,   104,   105,    88,     0,    89,     0,     0,
       0,     0,   283,    91,    92,    93,    94,    95,    96,    97,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     107,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   110,
     439,     0,     0,     0,   104,   105,     0,   112,   113,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,   107,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     110,   690,     0,     0,     0,     0,     0,     0,   112,   113,
      50,    51,    52,    53,    54,    55,     0,    56,     0,    57,
      58,    59,    60,    61,    62,    63,    64,    65,    66,    67,
      68,    69,    70,    71,    72,    73,    74,    75,    76,    77,
      78,    79,    80,    81,    82,    83,    84,    85,    86,    87,
       0,     0,     0,     0,    88,     0,    89,     0,     0,     0,
       0,    90,    91,    92,    93,    94,    95,    96,    97,     0,
       0,    50,    51,    52,    53,    54,    55,     0,    56,     0,
      57,    58,    59,    60,    61,    62,    63,    64,    65,    66,
      67,    68,    69,    70,    71,    72,    73,    74,    75,    76,
      77,    78,    79,    80,    81,    82,    83,    84,    85,    86,
      87,     0,     0,   104,   105,    88,     0,    89,     0,     0,
       0,     0,    90,    91,    92,    93,    94,    95,    96,    97,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     107,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   110,
     707,     0,     0,     0,   104,   105,     0,   112,   113,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,   107,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     110,   854,     0,     0,     0,     0,     0,     0,   112,   113,
      50,    51,    52,    53,    54,    55,     0,    56,     0,    57,
      58,    59,    60,    61,    62,    63,    64,    65,    66,    67,
      68,    69,    70,    71,    72,    73,    74,    75,    76,    77,
      78,    79,    80,    81,    82,    83,    84,    85,    86,    87,
       0,     0,     0,     0,    88,     0,    89,     0,     0,     0,
       0,   283,    91,    92,    93,    94,    95,    96,    97,     0,
       0,    50,    51,    52,    53,    54,    55,     0,    56,     0,
      57,    58,    59,    60,    61,    62,    63,    64,    65,    66,
      67,    68,    69,    70,    71,    72,    73,    74,    75,    76,
      77,    78,    79,    80,    81,    82,    83,    84,    85,    86,
      87,     0,     0,   104,   105,    88,     0,    89,     0,     0,
       0,     0,   283,    91,    92,    93,    94,    95,    96,    97,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     107,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   110,
     670,     0,     0,     0,   104,   105,     0,   112,   113,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,   107,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     110,   572,     0,     0,     0,     0,     0,     0,   112,   113,
     263,    42,    43,    44,    45,    46,    47,    48,    49,    50,
      51,    52,    53,    54,     0,     0,    56,     0,    57,    58,
      59,    60,    61,    62,    63,    64,    65,    66,    67,    68,
      69,    70,    71,    72,    73,    74,    75,    76,    77,    78,
      79,    80,    81,    82,    83,    84,    85,    86,    87,  -513,
    -513,     0,  -513,    88,     0,    89,     0,     0,  -513,     0,
       0,     0,     0,    50,    51,    52,    53,    54,    55,     0,
      56,     0,    57,    58,    59,    60,    61,    62,    63,    64,
      65,    66,    67,    68,    69,    70,    71,    72,    73,    74,
      75,    76,    77,    78,    79,    80,    81,    82,    83,    84,
      85,    86,    87,     0,     0,     0,     0,    88,     0,    89,
       0,     0,   104,   105,    90,    91,    92,    93,    94,    95,
      96,    97,     0,     0,     0,    50,    51,    52,    53,    54,
      55,     0,    56,     0,    57,    58,    59,    60,    61,    62,
      63,    64,    65,    66,    67,    68,    69,    70,    71,    72,
      73,    74,    75,    76,    77,    78,    79,    80,    81,    82,
      83,    84,    85,    86,    87,     0,   104,   105,   110,    88,
       0,    89,     0,     0,     0,     0,    90,    91,    92,    93,
      94,    95,    96,    97,     0,     0,     0,     0,     0,     0,
       0,     0,     0,   107,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   110,   321,     0,     0,     0,     0,   104,   105,
     112,   113,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   107,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   110,   626,     0,     0,     0,     0,
       0,     0,   112,   113,    50,    51,    52,    53,    54,    55,
       0,    56,     0,    57,    58,    59,    60,    61,    62,    63,
      64,    65,    66,    67,    68,    69,    70,    71,    72,    73,
      74,    75,    76,    77,    78,    79,    80,    81,    82,    83,
      84,    85,    86,    87,     0,     0,     0,     0,    88,     0,
      89,     0,     0,     0,     0,   283,    91,    92,    93,    94,
      95,    96,    97,     0,     0,    50,    51,    52,    53,    54,
      55,     0,    56,     0,    57,    58,    59,    60,    61,    62,
      63,    64,    65,    66,    67,    68,    69,    70,    71,    72,
      73,    74,    75,    76,    77,    78,    79,    80,    81,    82,
      83,    84,    85,    86,    87,     0,     0,   104,   105,    88,
       0,    89,     0,     0,     0,     0,   283,    91,    92,    93,
      94,    95,    96,    97,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   107,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,   110,   939,     0,     0,     0,   104,   105,
       0,   112,   113,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   107,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   110,   854,     0,     0,     0,     0,
       0,     0,   112,   113,    50,    51,    52,    53,    54,    55,
       0,    56,     0,    57,    58,    59,    60,    61,    62,    63,
      64,    65,    66,    67,    68,    69,    70,    71,    72,    73,
      74,    75,    76,    77,    78,    79,    80,    81,    82,    83,
      84,    85,    86,    87,     0,     0,     0,     0,    88,     0,
      89,     0,     0,     0,     0,   283,    91,    92,    93,    94,
      95,    96,    97,     0,     0,    50,    51,    52,    53,    54,
      55,     0,    56,     0,    57,    58,    59,    60,    61,    62,
      63,    64,    65,    66,    67,    68,    69,    70,    71,    72,
      73,    74,    75,    76,    77,    78,    79,    80,    81,    82,
      83,    84,    85,    86,    87,     0,     0,   104,   105,    88,
       0,    89,     0,     0,     0,     0,   283,    91,    92,    93,
      94,    95,    96,    97,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   107,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,   110,   698,     0,     0,     0,   104,   105,
       0,   112,   113,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   107,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   110,     0,     0,    50,    51,    52,
      53,    54,   112,   113,    56,     0,    57,    58,    59,    60,
      61,    62,    63,    64,    65,    66,    67,    68,    69,    70,
      71,    72,    73,    74,    75,    76,    77,    78,    79,    80,
      81,    82,    83,    84,    85,    86,    87,  -513,  -513,     0,
    -513,    88,     0,    89,     0,     0,  -513,    50,    51,    52,
      53,    54,     0,     0,    56,     0,    57,    58,    59,    60,
      61,    62,    63,    64,    65,    66,    67,    68,    69,    70,
      71,    72,    73,    74,    75,    76,    77,    78,    79,    80,
      81,    82,    83,    84,    85,    86,    87,  -513,  -513,     0,
    -513,    88,     0,    89,     0,     0,  -513,     0,     0,     0,
     104,   105,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   107,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     104,   105,     0,     0,     0,     0,   110,   698,     0,     0,
       0,     0,     0,     0,   112,   113,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   107,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,   110,   939,     0,    50,
      51,    52,    53,    54,   112,   113,    56,     0,    57,    58,
      59,    60,    61,    62,    63,    64,    65,    66,    67,    68,
      69,    70,    71,    72,    73,    74,    75,    76,    77,    78,
      79,    80,    81,    82,    83,    84,    85,    86,    87,  -513,
    -513,     0,  -513,    88,     0,    89,     0,     0,  -513,    56,
       0,    57,    58,    59,    60,    61,    62,    63,    64,    65,
      66,    67,    68,    69,    70,    71,    72,    73,    74,    75,
      76,    77,    78,    79,    80,    81,    82,    83,    84,    85,
      86,    87,     0,     0,   183,     0,    88,   184,    89,   185,
     186,     0,   187,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   104,   105,     0,     0,     0,     0,     0,   188,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   107,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   189,
     190,   191,     0,   192,   193,   104,   105,    15,    16,    17,
      18,    19,    20,    21,    22,   194,   195,   196,   110,     0,
     197,   198,   199,     0,   200,   201,   112,   113,     0,     0,
       0,     0,   107,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   202,     0,
       0,   110,   203,  1119,     0,     0,     0,     0,   204,   112,
     286,   205,   206,   207,   208,    56,     0,    57,    58,    59,
      60,    61,    62,    63,    64,    65,    66,    67,    68,    69,
      70,    71,    72,    73,    74,    75,    76,    77,    78,    79,
      80,    81,    82,    83,    84,    85,    86,    87,     0,     0,
     183,     0,    88,   184,    89,   185,   186,     0,   187,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   188,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   189,   190,   191,     0,   192,
     193,   104,   105,    15,    16,    17,    18,    19,    20,    21,
      22,   194,   195,   196,     0,     0,   197,   198,   199,     0,
     200,   201,     0,     0,     0,     0,     0,     0,   107,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   202,     0,     0,   110,   203,     0,
       0,     0,     0,     0,   204,   112,   113,   205,   206,   207,
     208,    50,    51,    52,    53,    54,    55,     0,    56,     0,
      57,    58,    59,    60,    61,    62,    63,    64,    65,    66,
      67,    68,    69,    70,    71,    72,    73,    74,    75,    76,
      77,    78,    79,    80,    81,    82,    83,    84,    85,    86,
      87,     0,     0,     0,     0,    88,     0,    89,     0,     0,
       0,     0,   283,    91,    92,    93,    94,    95,    96,    97,
       0,     0,     0,     0,     0,     0,     0,     1,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   104,   105,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     2,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     3,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,    50,    51,    52,    53,    54,    55,     0,    56,
     110,    57,    58,    59,    60,    61,    62,    63,    64,    65,
      66,    67,    68,    69,    70,    71,    72,    73,    74,    75,
      76,    77,    78,    79,    80,    81,    82,    83,    84,    85,
      86,    87,     0,     0,     0,     0,    88,     0,    89,     0,
       0,     0,     0,    90,    91,    92,    93,    94,    95,    96,
      97,     0,     0,     0,     0,     0,     0,     0,     1,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   104,   105,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     2,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     3,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,    50,    51,    52,    53,    54,     0,     0,
      56,   110,    57,    58,    59,    60,    61,    62,    63,    64,
      65,    66,    67,    68,    69,    70,    71,    72,    73,    74,
      75,    76,    77,    78,    79,    80,    81,    82,    83,    84,
      85,    86,    87,  -513,  -513,     0,  -513,    88,     0,    89,
       0,     0,  -513,    50,    51,    52,    53,    54,     0,     0,
      56,     0,    57,    58,    59,    60,    61,    62,    63,    64,
      65,    66,    67,    68,    69,    70,    71,    72,    73,    74,
      75,    76,    77,    78,    79,    80,    81,    82,    83,    84,
      85,    86,    87,     0,     0,     0,     0,    88,     0,    89,
       0,     0,     0,     0,     0,     0,   104,   105,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     1,
       0,     0,     0,     0,     0,     0,     0,   183,     0,     0,
     184,     0,   185,   186,     0,   187,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   188,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   110,     0,     0,     0,     0,     0,     0,     0,
       2,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   189,   190,   191,     3,   192,   193,   104,   105,
      15,    16,    17,    18,    19,    20,    21,    22,   194,   195,
     196,     0,     0,   197,   198,   199,     0,   200,   201,     0,
       0,   183,     0,     0,   184,   107,   185,   186,     0,   187,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
    1792,  1793,     0,     0,  1794,  1795,   188,     0,     0,     0,
       0,   202,  1922,     0,   110,   203,     0,     0,     0,     0,
       0,   204,   112,   113,   205,   206,   207,   208,     0,     0,
       0,     0,     0,     0,     0,     0,   189,   190,   191,     0,
     192,   193,   104,   105,    15,    16,    17,    18,    19,    20,
      21,    22,   194,   195,   196,     0,     0,   197,   198,   199,
     183,   200,   201,   184,     0,   185,   186,     0,   187,   107,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   188,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   202,   485,     0,   110,   203,
       0,   486,     0,     0,     0,   204,   112,   113,   205,   206,
     207,   208,     0,     0,     0,   189,   190,   191,     0,   709,
     193,   104,   105,    15,    16,    17,    18,    19,    20,    21,
      22,   194,   195,   196,     0,     0,   197,   198,   199,   183,
     200,   201,   184,     0,   185,   186,     0,   187,   107,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   188,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   202,   109,     0,   710,   711,     0,
       0,     0,   712,     0,   204,   112,   113,   205,   206,   207,
     208,     0,     0,     0,   189,   190,   191,     0,   192,   193,
     104,   105,    15,    16,    17,    18,    19,    20,    21,    22,
     194,   195,   196,     0,     0,   197,   198,   199,   183,   200,
     201,   184,     0,   185,   186,     0,   187,   107,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,   188,     0,     0,     0,     0,     0,     0,
       0,     0,     0,   202,  1198,     0,   110,   203,     0,     0,
       0,  1199,     0,   204,   112,   113,   205,   206,   207,   208,
       0,     0,     0,   189,   190,   191,     0,   192,   193,   104,
     105,    15,    16,    17,    18,    19,    20,    21,    22,   194,
     195,   196,     0,     0,   197,   198,   199,   183,   200,   201,
     184,     0,   185,   186,     0,   187,   107,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   188,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   202,   901,     0,   110,   203,  1203,     0,     0,
       0,     0,   204,   112,   113,   205,   206,   207,   208,     0,
       0,     0,   189,   190,   191,     0,   192,   193,   104,   105,
      15,    16,    17,    18,    19,    20,    21,    22,   194,   195,
     196,     0,     0,   197,   198,   199,   183,   200,   201,   184,
       0,   185,   186,     0,   187,   107,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,   188,     0,     0,     0,     0,     0,     0,     0,     0,
       0,   202,     0,     0,   110,   203,     0,     0,     0,   712,
       0,   204,   112,   113,   205,   206,   207,   208,     0,     0,
       0,   189,   190,   191,     0,   192,   193,   104,   105,    15,
      16,    17,    18,    19,    20,    21,    22,   194,   195,   196,
       0,     0,   197,   198,   199,   183,   200,   201,   184,     0,
     185,   186,     0,   187,   107,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     188,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     202,     0,     0,   110,   203,     0,     0,     0,   240,     0,
     204,   112,   113,   205,   206,   207,   208,     0,     0,     0,
     189,   190,   191,     0,   192,   193,   104,   105,    15,    16,
      17,    18,    19,    20,    21,    22,   194,   195,   196,     0,
       0,   197,   198,   199,   183,   200,   201,   184,     0,   185,
     186,     0,   187,   107,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   188,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   202,
     901,     0,   110,   203,     0,     0,     0,     0,     0,   204,
     112,   113,   205,   206,   207,   208,     0,     0,     0,   189,
     190,   191,     0,   192,   193,   104,   105,    15,    16,    17,
      18,    19,    20,    21,    22,   194,   195,   196,     0,     0,
     197,   198,   199,   183,   200,   201,   184,     0,   185,   186,
       0,   187,   107,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   188,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   202,     0,
       0,   110,   203,     0,     0,   929,     0,     0,   204,   112,
     113,   205,   206,   207,   208,     0,     0,     0,   189,   190,
     191,     0,   192,   193,   104,   105,    15,    16,    17,    18,
      19,    20,    21,    22,   194,   195,   196,     0,     0,   197,
     198,   199,   183,   200,   201,   184,     0,   185,   186,     0,
     187,   107,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   188,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   202,     0,     0,
     110,   203,  1022,     0,     0,     0,     0,   204,   112,   286,
     205,   206,   207,   208,     0,     0,     0,   189,   190,   191,
       0,   192,   193,   104,   105,    15,    16,    17,    18,    19,
      20,    21,    22,   194,   195,   196,     0,     0,   197,   198,
     199,   183,   200,   201,   184,     0,   185,   186,     0,   187,
     107,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,   188,     0,     0,     0,
       0,     0,     0,     0,     0,     0,   202,     0,     0,   110,
     203,  1048,     0,     0,     0,     0,   204,   112,   113,   205,
     206,   207,   208,     0,     0,     0,   189,   190,   191,     0,
     192,   193,   104,   105,    15,    16,    17,    18,    19,    20,
      21,    22,   194,   195,   196,     0,     0,   197,   198,   199,
     183,   200,   201,   184,     0,   185,   186,     0,   187,   107,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   188,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   202,  1434,     0,   110,   203,
       0,     0,     0,     0,     0,   204,   112,   113,   205,   206,
     207,   208,     0,     0,     0,   189,   190,   191,     0,   192,
     193,   104,   105,    15,    16,    17,    18,    19,    20,    21,
      22,   194,   195,   196,     0,     0,   197,   198,   199,   183,
     200,   201,   184,     0,   185,   186,     0,   187,   107,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   188,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   202,     0,     0,   110,   203,  1594,
       0,     0,     0,     0,   204,   112,   113,   205,   206,   207,
     208,     0,     0,     0,   189,   190,   191,     0,   192,   193,
     104,   105,    15,    16,    17,    18,    19,    20,    21,    22,
     194,   195,   196,     0,     0,   197,   198,   199,   183,   200,
     201,   184,     0,   185,   186,     0,   187,   107,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,   188,     0,     0,     0,     0,     0,     0,
       0,     0,     0,   202,     0,     0,   110,   203,     0,     0,
       0,  1659,     0,   204,   112,   113,   205,   206,   207,   208,
       0,     0,     0,   189,   190,   191,     0,   192,   193,   104,
     105,    15,    16,    17,    18,    19,    20,    21,    22,   194,
     195,   196,     0,     0,   197,   198,   199,   183,   200,   201,
     184,     0,   185,   186,     0,   187,   107,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   188,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   202,     0,     0,   110,   203,     0,     0,     0,
    1850,     0,   204,   112,   113,   205,   206,   207,   208,     0,
       0,     0,   189,   190,   191,     0,   192,   193,   104,   105,
      15,    16,    17,    18,    19,    20,    21,    22,   194,   195,
     196,     0,     0,   197,   198,   199,   183,   200,   201,   184,
       0,   185,   186,     0,   187,   107,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,   188,     0,     0,     0,     0,     0,     0,     0,     0,
       0,   202,     0,  1994,   110,   203,     0,     0,     0,     0,
       0,   204,   112,   113,   205,   206,   207,   208,     0,     0,
       0,   189,   190,   191,     0,   192,   193,   104,   105,    15,
      16,    17,    18,    19,    20,    21,    22,   194,   195,   196,
       0,     0,   197,   198,   199,   183,   200,   201,   184,     0,
     185,   186,     0,   187,   107,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     188,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     202,  1999,     0,   110,   203,     0,     0,     0,     0,     0,
     204,   112,   113,   205,   206,   207,   208,     0,     0,     0,
     189,   190,   191,     0,   192,   193,   104,   105,    15,    16,
      17,    18,    19,    20,    21,    22,   194,   195,   196,     0,
       0,   197,   198,   199,     0,   200,   201,     0,     0,   183,
       0,     0,   184,   107,   185,   186,     0,   187,  2098,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   188,     0,     0,     0,     0,   202,
    2009,     0,   110,   203,     0,     0,     0,     0,     0,   204,
     112,   113,   205,   206,   207,   208,     0,     0,     0,     0,
       0,     0,     0,     0,   189,   190,   191,     0,   192,   193,
     104,   105,    15,    16,    17,    18,    19,    20,    21,    22,
     194,   195,   196,     0,     0,   197,   198,   199,   183,   200,
     201,   184,     0,   185,   186,     0,   187,   107,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,   188,     0,     0,     0,     0,     0,     0,
       0,     0,     0,   202,     0,     0,   110,   203,     0,     0,
       0,     0,     0,   204,   112,   113,   205,   206,   207,   208,
       0,     0,     0,   189,   190,   191,     0,   192,   193,   104,
     105,    15,    16,    17,    18,    19,    20,    21,    22,   194,
     195,   196,     0,     0,   197,   198,   199,   183,   200,   201,
     184,     0,   185,   186,     0,   187,   107,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   188,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   202,  2105,     0,   110,   203,     0,     0,     0,
       0,     0,   204,   112,   113,   205,   206,   207,   208,     0,
       0,     0,   189,   190,   191,     0,   192,   193,   104,   105,
      15,    16,    17,    18,    19,    20,    21,    22,   194,   195,
     196,     0,     0,   197,   198,   199,   183,   200,   201,   184,
       0,   185,   186,     0,   187,   107,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,   188,     0,     0,     0,     0,     0,     0,     0,     0,
       0,   202,  2107,     0,   110,   203,     0,     0,     0,     0,
       0,   204,   112,   113,   205,   206,   207,   208,     0,     0,
       0,   189,   190,   191,     0,   192,   193,   104,   105,    15,
      16,    17,    18,    19,    20,    21,    22,   194,   195,   196,
       0,     0,   197,   198,   199,   183,   200,   201,   184,     0,
     185,   186,     0,   187,   107,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     188,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     202,  2164,     0,   110,   203,     0,     0,     0,     0,     0,
     204,   112,   113,   205,   206,   207,   208,     0,     0,     0,
     189,   190,   191,     0,   192,   193,   104,   105,    15,    16,
      17,    18,    19,    20,    21,    22,   194,   195,   196,     0,
       0,   197,   198,   199,   183,   200,   201,   184,     0,   185,
     186,     0,   187,   107,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   188,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   202,
    2166,     0,   110,   203,     0,     0,     0,     0,     0,   204,
     112,   113,   205,   206,   207,   208,     0,     0,     0,   189,
     190,   191,     0,   192,   193,   104,   105,    15,    16,    17,
      18,    19,    20,    21,    22,   194,   195,   196,     0,     0,
     197,   198,   199,   183,   200,   201,   184,     0,   185,   186,
       0,   187,   107,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   188,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   202,  2168,
       0,   110,   203,     0,     0,     0,     0,     0,   204,   112,
     113,   205,   206,   207,   208,     0,     0,     0,   189,   190,
     191,     0,   192,   193,   104,   105,    15,    16,    17,    18,
      19,    20,    21,    22,   194,   195,   196,     0,     0,   197,
     198,   199,   183,   200,   201,   184,     0,   185,   186,     0,
     187,   107,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   188,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   202,  2174,     0,
     110,   203,     0,     0,     0,     0,     0,   204,   112,   113,
     205,   206,   207,   208,     0,     0,     0,   189,   190,   191,
       0,   192,   193,   104,   105,    15,    16,    17,    18,    19,
      20,    21,    22,   194,   195,   196,     0,     0,   197,   198,
     199,   183,   200,   201,   184,     0,   185,   186,     0,   187,
     107,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,   188,     0,     0,     0,
       0,     0,     0,     0,     0,     0,   202,  2176,     0,   110,
     203,     0,     0,     0,     0,     0,   204,   112,   113,   205,
     206,   207,   208,     0,     0,     0,   189,   190,   191,     0,
     192,   193,   104,   105,    15,    16,    17,    18,    19,    20,
      21,    22,   194,   195,   196,     0,     0,   197,   198,   199,
     183,   200,   201,   184,     0,   185,   186,     0,   187,   107,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   188,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   202,  2220,     0,   110,   203,
       0,     0,     0,     0,     0,   204,   112,   113,   205,   206,
     207,   208,     0,     0,     0,   189,   190,   191,     0,   192,
     193,   104,   105,    15,    16,    17,    18,    19,    20,    21,
      22,   194,   195,   196,     0,     0,   197,   198,   199,   183,
     200,   201,   184,     0,   185,   186,     0,   187,   107,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   188,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   202,  2222,     0,   110,   203,     0,
       0,     0,     0,     0,   204,   112,   113,   205,   206,   207,
     208,     0,     0,     0,   189,   190,   191,     0,   192,   193,
     104,   105,    15,    16,    17,    18,    19,    20,    21,    22,
     194,   195,   196,     0,     0,   197,   198,   199,   183,   200,
     201,   184,     0,   185,   186,     0,   187,   107,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,   188,     0,     0,     0,     0,     0,     0,
       0,     0,     0,   202,  2224,     0,   110,   203,     0,     0,
       0,     0,     0,   204,   112,   113,   205,   206,   207,   208,
       0,     0,     0,   189,   190,   191,     0,   192,   193,   104,
     105,    15,    16,    17,    18,    19,    20,    21,    22,   194,
     195,   196,     0,     0,   197,   198,   199,   183,   200,   201,
     184,     0,   185,   186,     0,   187,   107,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   188,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   202,  2248,     0,   110,   203,     0,     0,     0,
       0,     0,   204,   112,   113,   205,   206,   207,   208,     0,
       0,     0,   189,   190,   191,     0,   192,   193,   104,   105,
      15,    16,    17,    18,    19,    20,    21,    22,   194,   195,
     196,     0,     0,   197,   198,   199,   183,   200,   201,   184,
       0,   185,   186,     0,   187,   107,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,   188,     0,     0,     0,     0,     0,     0,     0,     0,
       0,   202,  2250,     0,   110,   203,     0,     0,     0,     0,
       0,   204,   112,   113,   205,   206,   207,   208,     0,     0,
       0,   189,   190,   191,     0,   192,   193,   104,   105,    15,
      16,    17,    18,    19,    20,    21,    22,   194,   195,   196,
       0,     0,   197,   198,   199,   183,   200,   201,   184,     0,
     185,   186,     0,   187,   107,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     188,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     202,  2252,     0,   110,   203,     0,     0,     0,     0,     0,
     204,   112,   113,   205,   206,   207,   208,     0,     0,     0,
     189,   190,   191,     0,   192,   193,   104,   105,    15,    16,
      17,    18,    19,    20,    21,    22,   194,   195,   196,     0,
       0,   197,   198,   199,   183,   200,   201,   184,     0,   185,
     186,     0,   187,   107,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   188,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   448,
       0,     0,   110,   203,     0,     0,     0,     0,     0,   204,
     112,   113,   205,   206,   207,   208,     0,     0,     0,   189,
     190,   191,     0,   192,   193,   104,   105,    15,    16,    17,
      18,    19,    20,    21,    22,   194,   195,   196,     0,     0,
     197,   198,   199,   183,   200,   201,   184,     0,   185,   186,
       0,   187,   107,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   188,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   451,     0,
       0,   110,   203,     0,     0,     0,     0,     0,   204,   112,
     113,   205,   206,   207,   208,     0,     0,     0,   189,   190,
     191,     0,   192,   193,   104,   105,    15,    16,    17,    18,
      19,    20,    21,    22,   194,   195,   196,     0,     0,   197,
     198,   199,   183,   200,   201,   184,     0,   185,   186,     0,
     187,   107,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   188,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   202,     0,     0,
     110,   203,     0,     0,     0,     0,     0,   204,   112,   113,
     205,   206,   207,   208,     0,     0,     0,   189,   190,   191,
       0,   192,   193,   104,   105,    15,    16,    17,    18,    19,
      20,    21,    22,   194,   195,   196,     0,     0,   197,   198,
     199,   183,   200,   201,   184,     0,   185,   186,     0,   187,
     107,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,   188,     0,     0,     0,
       0,     0,     0,     0,     0,     0,   464,     0,     0,   110,
     203,     0,     0,     0,     0,     0,   204,   112,   113,   205,
     206,   207,   208,     0,     0,     0,   189,   190,   191,     0,
     192,   193,   104,   105,    15,    16,    17,    18,    19,    20,
      21,    22,   194,   195,   196,     0,     0,   197,   198,   199,
     183,   200,   201,   184,     0,   185,   186,     0,   187,   107,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   188,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   520,     0,     0,   110,   203,
       0,     0,     0,     0,     0,   204,   112,   113,   205,   206,
     207,   208,     0,     0,     0,   189,   190,   191,     0,   192,
     193,   104,   105,    15,    16,    17,    18,    19,    20,    21,
      22,   194,   195,   196,     0,     0,   197,   198,   199,   183,
     200,   201,   184,     0,   185,   186,     0,   187,   107,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   188,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   202,     0,     0,   110,   203,     0,
       0,     0,     0,     0,   204,   112,   286,   205,   206,   207,
     208,     0,     0,     0,   189,   190,   191,     0,   192,   193,
     104,   105,    15,    16,    17,    18,    19,    20,    21,    22,
     194,   195,   196,     0,     0,   197,   198,   199,     0,   200,
     201,     0,     0,     0,     0,     0,     0,   107,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,   202,     0,     0,   110,   203,     0,     0,
       0,     0,     0,   204,   112,   838,   205,   206,   207,   208,
     263,    42,    43,    44,    45,    46,    47,    48,    49,    50,
      51,    52,    53,    54,     0,     0,    56,     0,    57,    58,
      59,    60,    61,    62,    63,    64,    65,    66,    67,    68,
      69,    70,    71,    72,    73,    74,    75,    76,    77,    78,
      79,    80,    81,    82,    83,    84,    85,    86,    87,     0,
       0,     0,     0,    88,     0,    89,   263,    42,    43,    44,
      45,    46,    47,    48,    49,    50,    51,    52,    53,    54,
       0,     0,    56,     0,    57,    58,    59,    60,    61,    62,
      63,    64,    65,    66,    67,    68,    69,    70,    71,    72,
      73,    74,    75,    76,    77,    78,    79,    80,    81,    82,
      83,    84,    85,    86,    87,     0,     0,     0,     0,    88,
     264,    89,   265,   266,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,   458,     0,   459,   460
};

static const yytype_int16 yycheck[] =
{
       3,   712,   356,   646,   202,   171,     9,   239,   382,     7,
     291,    30,  1486,   108,   108,   356,   399,  1239,   342,   723,
     291,  1252,  1651,   108,    38,     3,   293,   356,    31,   251,
      33,     9,   682,    36,   684,    38,   454,    40,   651,   475,
     356,   356,   108,   108,   657,   108,   356,   261,   175,   898,
     110,   356,   650,  1647,  1245,    33,   118,  1651,    36,   356,
     553,  1145,   791,   204,  1258,    31,   646,   874,    31,  1149,
     356,   366,    38,   500,   803,    38,   503,     1,    31,   253,
     356,  1992,   671,   932,  1233,    38,   100,     0,    97,  1379,
    1470,   646,  1988,   646,   146,    98,    99,   100,  1388,     1,
     395,  1211,    91,  1213,     0,   108,    31,  1210,   253,   365,
      82,   114,   407,    38,    82,   118,   372,   646,    79,   245,
      98,    99,   107,   126,   108,    82,   138,   883,   131,   134,
     886,   134,  2055,   185,   100,   138,    93,   100,   394,    13,
      14,    15,    16,    17,    10,   652,   291,   100,   126,   656,
     406,   144,   118,  2055,   293,   662,    96,  1237,   285,   169,
     169,   646,   646,   170,   159,   131,    79,   172,   134,   130,
     177,    39,   138,   176,    96,   100,   179,  2055,   273,   273,
     169,    10,   689,    79,   145,   169,    84,    85,   273,   696,
     185,  1011,   262,  1384,  2117,   906,    82,     0,   176,   192,
     366,   179,   116,   117,   331,   126,   209,   273,   273,   194,
     273,    97,  1652,   942,  1504,  2117,   177,   130,   171,   169,
    1069,   240,   194,   184,    82,  1454,   194,   169,  1668,   395,
    2029,   243,   145,   177,   130,    79,   729,   177,    31,  2117,
      98,   407,   245,   193,   313,    38,  1066,   128,   317,   145,
     253,   175,   176,   175,   166,   177,  2152,  2056,   172,  1647,
     118,   356,   356,  1651,  1652,   177,  1086,   245,   434,   272,
     273,   356,   146,   120,   176,   273,   119,   770,    31,   177,
    1668,   193,   285,    84,    85,    38,   130,   290,   291,   782,
     356,   356,   173,   356,  1516,  1517,  1445,   144,  2209,   167,
     143,   145,   168,   501,  1233,  1385,   272,   100,   575,   450,
     175,   314,   290,   179,  1604,   318,  1470,  1427,   184,  2118,
     185,   324,    79,   385,   171,   328,   177,  1430,  1431,  1432,
     328,   284,  1526,   177,   202,  2246,   314,   340,   175,   168,
     318,  2140,   345,   194,   168,   138,   175,   100,  1168,   352,
     179,   175,   128,   356,   357,   184,   623,   194,   324,   777,
     778,   959,   328,  1803,   424,   175,   188,   345,   635,  1012,
     194,   754,   169,   130,   377,   185,   177,   731,   440,   762,
     169,   134,   385,  1190,   387,  1192,    20,   118,   145,  2188,
     731,   357,    31,   396,   718,   398,   218,   219,   401,    38,
     131,  1014,   731,   134,   957,   408,   408,   138,   582,   387,
     999,   473,   169,   366,   768,   731,   731,  1146,   396,   385,
     398,   731,   425,   426,   426,   428,   731,   768,  1026,   432,
     408,   867,  1012,   436,   731,   401,   575,   582,   359,   768,
     361,   444,   395,  1527,   169,   731,   202,   368,   426,   262,
     243,   146,   768,   768,   407,   731,  1836,  1012,   768,  1012,
     887,   100,   684,   768,   590,   287,   444,   593,    68,    69,
     436,   768,   957,   957,  1294,  1295,   120,  1917,   346,   174,
    1920,   434,   768,  1012,   623,   175,   546,   568,  1199,   492,
     185,   494,   768,     9,   497,   134,   635,  2155,   501,   138,
     144,   504,   758,   630,   194,   650,   801,    79,   194,  1703,
    1704,   592,   726,   177,   175,   647,  1445,    33,  1338,   175,
    2149,  1712,    82,   501,   445,   446,  2184,  1012,  1012,   185,
     194,  1685,  1920,   194,  1688,  1689,   675,   793,  1799,    99,
     293,   272,   169,   546,   800,  1249,   131,   686,  1055,   805,
     553,   969,   621,  2211,   169,  2149,    79,   975,   130,   562,
     563,    84,    85,   695,   567,   433,   159,   175,  2042,  1798,
     697,   174,   175,   145,  1803,  1424,   708,   177,   439,   582,
     448,   174,   175,   451,   562,   563,   194,   590,   194,   567,
     593,    31,   185,   324,   194,   727,   464,   328,    38,   669,
     175,   173,   605,   606,   243,   603,   175,   130,   606,   470,
     175,  1842,   590,   172,   173,   593,   185,   620,   621,   572,
     488,   146,   145,   692,  1117,    79,   357,    79,   169,   194,
     171,    31,   175,   717,   193,   801,   731,   731,    38,   605,
     606,   639,   185,   646,   175,   168,   731,   650,   401,  1843,
     710,   473,   520,    79,   385,   180,   181,   175,  1256,   177,
     100,  1922,  1923,   194,    79,   731,   731,   175,   731,   175,
     401,   674,  1315,   768,   768,  1325,   130,   680,   130,   185,
     633,   131,  1836,   768,   437,   824,   194,   169,  1917,  1302,
    1303,   145,   448,   145,   176,   451,   674,   453,   139,   140,
     100,   992,   524,   175,   130,   175,  1417,   710,   464,   712,
     175,   467,   468,   469,   846,   130,   168,   670,  1647,   145,
    1011,   194,  1651,  1652,   194,   728,   729,  1949,   731,   194,
     145,   171,   171,   731,     3,  1315,   863,   176,   138,  1668,
     743,   744,  2003,  2004,   175,  1026,   744,  1028,   189,   190,
    1243,   177,  1076,   168,   175,  1026,   131,  1028,   184,   973,
    1315,  2149,   401,   194,   520,   768,   769,   770,  2156,  2157,
     171,   171,   357,  2002,   175,  1066,  1130,   743,   744,   782,
     842,   784,   175,   781,  1051,  1634,  1315,  1636,    76,  1130,
     181,  2020,   175,   967,   175,  1086,   187,   188,   175,   175,
     173,  1130,  1400,   769,    65,   178,     3,    68,    69,   670,
      71,   194,   171,   194,  1130,  1130,    79,   194,   194,   172,
    1130,   682,   575,   182,   183,  1130,   952,    79,   175,   690,
     783,   173,   830,  1130,   171,    79,   178,   698,   251,   176,
     843,   171,   169,   841,  1130,   171,   176,   603,   801,    79,
     176,   436,   850,   171,  1130,   171,   669,   173,   176,    13,
      14,    15,    16,    17,  1003,   843,   169,   130,  2097,    79,
     623,  1010,  1004,  1005,   605,   606,   171,  1168,   130,  1024,
     175,  1026,   145,  1028,  1534,  1535,   130,   956,  1877,   757,
    1879,   894,  1148,   145,    79,   898,   590,   765,   711,   593,
     130,   145,   146,   906,     3,   168,   128,   357,   169,   169,
       9,   171,  1051,   173,    31,   145,   168,  1560,   116,   117,
     130,    38,   675,   844,   792,   994,   366,   941,   169,   932,
     169,   934,  1306,   945,    33,   145,   804,    36,   941,   169,
     943,    40,   171,  1165,  1327,   130,   175,   177,  1659,   952,
      53,    54,  1084,    56,   184,   395,   934,   169,   168,    62,
     145,  1665,   116,   117,   180,   943,   366,   407,    13,    14,
      15,    16,    17,    79,   952,   941,   182,   183,   941,   428,
    1560,  1050,   357,   100,   169,   186,   436,   179,   941,    79,
    1074,  1920,   177,   854,   434,   395,   191,   171,    79,    98,
      99,   175,   171,  1294,  1295,  1560,   175,   407,    79,  1012,
     171,  1335,   743,   744,   175,   114,   941,   143,   172,  1512,
     171,  1024,   175,  1026,   130,  1028,   439,   126,   169,   171,
    1028,  1560,   173,   175,   434,  1130,  1130,   859,   438,   145,
     130,   172,   864,   168,   997,  1130,  1750,  1338,   169,   130,
     171,   169,   173,    79,   171,   145,    79,   470,   193,   130,
     882,   436,   143,   169,   145,  1068,  1069,   173,   169,   177,
     171,   824,   173,  1076,   145,    79,  1079,   176,   939,   169,
     179,   137,   138,   173,   837,  1259,  1260,   191,   169,    79,
    1068,    79,   173,   169,   850,   141,   142,  1515,   169,   180,
     181,   128,   173,  1325,   130,  1244,   171,   130,   171,    65,
     209,   171,    68,    69,  1117,    71,   929,  1201,   171,   145,
    1204,   171,   145,   143,    79,   175,   130,  1130,   171,  1132,
    1133,   992,  1130,  1145,   171,  1133,   997,   146,  1222,  1850,
     130,   145,   130,   169,   174,   168,   245,   173,   941,   169,
    1011,   169,   945,   173,   253,   145,  1159,   145,   743,   744,
     180,   181,   174,   175,   171,   169,  1132,  1133,   175,   173,
     146,  1174,  1317,   193,   169,   130,   171,   999,   173,   169,
    1264,   169,   174,   173,   769,   173,   285,   169,   941,   169,
     145,   290,   175,   173,  1192,   169,  1199,   646,    13,    14,
      15,    16,    17,    22,   171,  1066,   143,  1210,   175,  1212,
    1593,   169,   169,  1640,   169,   314,   173,   169,   173,   318,
    2149,   173,   171,   174,   175,  1086,   175,  2156,  2157,   169,
    1233,  1234,   169,  1245,   175,   171,   173,   169,    79,   175,
    1243,   173,   108,   180,   181,  1166,   345,   171,   169,   366,
    1003,   175,    79,   352,   116,   117,  1234,   670,  1126,  1329,
     169,  1331,  1265,   177,    79,   180,   181,  1080,    96,    79,
    1233,   177,  1470,     3,    84,    85,  1144,   690,   395,  1147,
    1233,  1562,  1563,  1151,   194,   698,   171,  1265,   387,   130,
     407,  1562,  1563,   743,   744,   171,   171,   396,  1051,   398,
     175,   171,   941,   130,   145,  1308,   945,  1168,  1233,   408,
     759,   175,  1315,  1535,  1317,   130,    79,   434,   145,   769,
     130,   532,   533,   534,   535,    79,   425,   426,   169,   428,
     145,   146,   173,   432,  1418,   145,   174,    13,    14,    15,
      16,    17,   169,   175,  1518,   444,   173,   121,   122,   123,
     124,   125,  1145,   171,   172,  1296,   177,  1179,  1180,  1181,
     171,   801,  1381,   193,   175,    77,  1307,   130,   743,   744,
     143,   177,  1384,   171,  1196,  1197,   130,   175,     5,   171,
     171,   830,   145,   175,   175,  1326,    13,    14,    15,    16,
      17,   145,   177,   492,   769,   494,   169,   169,   497,  1340,
     173,   801,   501,    79,   171,   504,   169,   180,   181,   177,
     173,   175,   176,  1226,  1417,   169,  1561,  1562,  1563,   173,
    1176,  1424,   171,   171,   873,   171,   175,  1430,  1431,  1432,
     525,   526,   527,  1294,  1295,  1519,  1439,   174,   175,   171,
    1233,   854,  1363,   175,   171,  1448,   193,   546,  1451,  1452,
    1453,   171,  1245,  1456,   130,   175,  1459,  1398,   174,   175,
      79,  1439,    79,   562,   563,   171,   171,   171,   567,   145,
     175,   175,    79,  1451,  1452,  1453,   171,  1338,  1456,   171,
    1233,  1647,  1445,   582,   171,  1651,   171,   173,  1500,   169,
     175,   590,  1445,  1496,   593,    79,  1499,  1500,   169,  2190,
      18,   941,  1505,  2194,   174,   175,  1145,  1510,   957,  1512,
     193,   130,  1744,   130,   173,  1527,  1329,   175,  1331,  1387,
    1445,   620,   621,   130,   174,   175,   145,  1505,   145,   176,
    1884,   176,  1510,  1499,  1500,   984,  2029,   169,   145,   988,
     193,   941,  1626,  1884,   174,   175,   130,  1132,  1133,  1611,
     169,   171,   169,   171,   173,  1884,   173,  1560,  1561,  1562,
    1563,   145,   169,  1012,   193,  1563,   173,   171,  1884,  1884,
    1872,  1873,  1874,   171,  1884,   674,  1444,    79,   171,  1884,
     171,   680,  1601,  1032,   997,   169,   171,  1884,  1602,   173,
    1039,  1384,   174,   175,  1233,  1463,  1537,  1538,  1884,  1602,
     158,   159,  1470,   171,   162,   163,  1245,   171,  1884,   174,
     175,  2038,   171,  1554,  1828,  1556,   428,   174,   175,  1973,
    1607,  1608,  1609,  1445,   143,   169,  1710,   185,   130,   728,
     177,  1634,  1973,  1636,  1575,   177,  1602,  1869,  1708,  1602,
    1892,  1893,  1894,   145,  1973,    79,   174,   175,   177,  1602,
     169,   175,  1445,   194,   173,   171,  1659,  1973,  1973,    98,
      99,   180,   181,  1973,   174,   175,   174,   169,  1973,   174,
     175,   173,   171,  1534,   174,   175,  1973,  1602,  1681,  1682,
    1878,   174,  1132,  1133,   801,   784,  1135,  1973,  1691,   174,
     175,   175,  1445,  1755,  1647,   171,   130,  1973,  1651,  1652,
    1712,   175,   176,  1706,   175,   158,   159,  1500,   171,   162,
     163,   145,    84,    85,  1470,  1668,    13,    14,    15,    16,
      17,    18,  1647,  1937,  1808,  1691,  1651,  1652,  1706,  1743,
     175,   176,   185,   175,  1527,   169,   171,     3,   171,   173,
    1743,   194,   171,  1668,   843,  1384,  1499,    13,    14,    15,
      16,    17,  1165,   528,   529,   171,  1759,  1132,  1133,  1172,
    1763,  1845,  1846,  2117,   530,   531,   536,   537,  1499,  1500,
    1688,  1689,   171,  1641,  1642,  1787,  2117,  1743,  1893,  1894,
    1743,   171,   174,  1724,  1725,  1763,   174,  1790,  2117,   174,
    1743,   171,   168,  1233,  1797,    13,    14,    15,    16,    17,
      18,  2117,  2117,   171,   171,    77,  1445,  2117,   174,  1602,
     169,   132,  2117,   134,   135,   136,  1878,   340,  1743,    18,
    2117,  2035,  1690,    85,   941,  1274,   177,  1830,   184,  1278,
     194,  2117,   174,  1233,   174,   934,   174,   171,   171,   171,
     171,  2117,   171,   171,   943,   171,   171,  1850,   169,  1602,
     174,   172,   173,   952,  1647,   175,   177,   178,  1651,  1652,
    1499,  1500,   174,   168,  1620,   171,  1950,   171,   251,   171,
     171,  1955,   171,  1935,  1877,  1668,  1879,   171,   171,   171,
     171,  1884,   171,  1886,    22,   171,   171,   171,  1527,   171,
     171,  2030,  1895,   171,  1647,  1708,   171,   171,  1651,  1652,
    1903,  1904,  1351,   168,   287,   175,  1355,  1910,   177,     0,
    1359,   175,   171,   193,     5,  1668,  1919,  1895,  1988,  1712,
      13,    14,    15,    16,    17,    18,  1929,   175,  1931,     4,
       5,     6,     7,     8,     9,    10,    11,    12,  1691,   177,
     177,  1944,   171,  1946,  1947,  1948,  1395,   759,   171,    40,
    1743,   171,  1820,    13,    14,    15,    16,    17,    18,   171,
    1691,   175,   175,  1602,   174,  2027,   171,  1920,    18,  1068,
    1973,  1990,   168,  1976,  1977,  1973,  2190,   171,   171,  1977,
    2194,  2195,   177,  2149,   171,   177,   177,   176,   176,  1992,
    1743,   174,   174,  1996,  1787,  1920,   132,    72,  2001,    90,
     168,    14,   169,   169,  2023,  1445,   169,   169,  1647,  1831,
     169,   169,  1651,  1652,   169,   169,  2230,   194,   193,   176,
     176,   168,  2117,  2117,   175,   177,  2029,   177,  2031,  1668,
     114,   171,  2117,  1786,   118,   119,   120,   121,   122,   123,
     124,   125,  2256,   171,   135,  1445,  2260,   171,   174,   140,
     171,   174,  1691,   171,   174,   146,   439,   171,   171,   150,
    1159,   873,  2276,   171,   171,   156,  2069,  2070,   168,   168,
     171,   169,   168,  1712,   171,  1174,    87,   168,   194,   170,
    2150,  2084,  2152,   287,   169,  2088,   170,   470,   194,   173,
     194,   194,  1541,    18,    99,  2098,  1545,   169,   169,  1548,
    1500,  2104,   194,    97,  1743,   194,   194,   168,   177,   313,
     168,   175,   171,   317,  2117,  2118,  1233,   171,   171,   171,
     171,   194,  2192,   168,   171,   174,   174,  1920,   171,  1578,
     171,   171,   171,  1582,  1233,  1234,   168,  1586,   171,    64,
      65,    66,    67,    68,    69,    70,    71,  1786,  1787,   171,
     175,   169,  2118,  1906,   171,   169,  2159,   169,   168,   174,
     176,   252,  1602,    82,    82,   174,  1265,  1920,   194,   168,
     194,   169,   984,  1622,  1759,  1988,   988,   169,   171,   168,
     168,    82,   185,   185,    82,  2188,  2189,   710,   194,   712,
     573,  2189,   283,   194,   194,  2198,  2149,   194,   194,   176,
    2270,   168,  1602,  2156,  2157,   168,   168,  1647,   194,   173,
     301,  1651,  1652,   169,   305,  2037,   170,   185,   168,   185,
    1032,   176,  2188,  2189,  2149,   171,   114,  1039,  1668,   169,
     175,  2156,  2157,  2236,   171,   171,   327,   171,   171,  2242,
     170,  2244,   185,   185,   171,   174,   194,  1647,    82,   171,
     170,  1651,  1652,   168,   168,   176,   169,  1620,    31,   350,
     351,   171,  2265,   194,   171,    38,   171,  1906,  1668,   360,
     194,   194,   363,   364,  2277,   538,   367,   474,   539,   370,
     371,  1920,   373,  2286,   375,   540,   542,   670,   671,   541,
    1465,   545,  1877,  1231,  1879,  2246,  2263,   388,  2152,  2277,
     216,  1886,  2115,  1743,  1928,  2184,  1668,   690,  2286,  1759,
    1920,  2004,  2132,   404,  1835,   698,  2114,  1821,   409,  2187,
     411,  1821,   118,  1135,  2027,  2195,  2260,   100,  1445,  2113,
     421,  1234,  1611,  1611,  1611,    91,    13,  2150,   147,  2152,
    1439,   432,  2069,  1743,  1755,   118,  2205,   391,  1496,  1448,
    1523,  1848,  1451,  1452,  1453,  1076,  2149,  1456,   719,  2227,
    1459,  1694,   952,  2156,  2157,  1597,    36,   873,    -1,   573,
     873,   894,   158,   159,    -1,   898,   162,   163,   873,  2192,
      -1,    -1,    -1,   906,  1759,    -1,    -1,  1787,    -1,   175,
      -1,  1976,  1977,    -1,    -1,    -1,  2149,  1496,   171,   185,
      -1,    -1,   175,  2156,  2157,    -1,  1505,    -1,   194,   932,
      -1,  1510,    -1,    -1,    -1,    -1,    -1,   621,    95,    -1,
      13,    14,    15,    16,    17,    -1,    -1,  1877,    -1,  1879,
      -1,    -1,   103,    -1,    -1,   639,  1886,   114,    -1,   116,
     117,   118,   119,   120,   121,   122,   123,   124,   125,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,  2270,    -1,    -1,
      -1,    -1,  1274,    -1,    -1,    -1,  1278,   671,   139,    -1,
     243,   854,    -1,   144,    -1,   271,   147,    -1,   149,    -1,
    1920,    -1,    -1,    -1,  2069,  1602,    79,   578,   692,    -1,
      -1,   287,   169,    -1,    -1,   586,    -1,    -1,   589,    -1,
      -1,    -1,  1877,    -1,  1879,    -1,    -1,    -1,    -1,    -1,
    2149,  1886,   285,    -1,    -1,    -1,    -1,  2156,  2157,    -1,
    1920,   192,    -1,    -1,   615,    -1,  1976,  1977,    -1,    -1,
    1647,    -1,    -1,  2118,  1651,  1652,    -1,   130,    -1,  1351,
      -1,    -1,    -1,  1355,    -1,    -1,  1069,  1359,    -1,    -1,
     143,  1668,   145,  1076,    -1,   328,  1079,    -1,   331,   650,
     651,    -1,   111,   654,   655,    -1,   657,    -1,   659,   660,
      -1,    -1,    -1,   664,   665,    -1,   169,    -1,    -1,    -1,
     173,    -1,  1681,  1682,    -1,    -1,    -1,   180,   181,   385,
      -1,    -1,    -1,   366,    -1,    -1,    79,    -1,    -1,    -1,
      -1,  1976,  1977,  2188,  2189,    -1,    -1,  1706,    -1,    -1,
     383,    -1,   385,    -1,   997,    -1,   999,    -1,    -1,  2069,
      -1,    -1,   395,    -1,   295,   296,  1743,   298,    -1,   300,
      -1,   114,    -1,    -1,   407,   118,   119,   120,   121,   122,
     123,   124,   125,    -1,   440,    -1,    -1,   130,    -1,    -1,
      -1,    -1,   448,    -1,    -1,    -1,    -1,   748,   454,    -1,
      -1,   434,   145,    -1,  1763,    -1,    -1,   440,  2118,    -1,
     103,    -1,    -1,    -1,    -1,    -1,  1199,   473,    -1,    -1,
      -1,   772,    -1,    -1,    -1,    -1,    -1,  1210,    -1,  1212,
      -1,  1790,    -1,    -1,  2069,    -1,    -1,    -1,  1797,    -1,
     473,   134,    -1,    -1,    -1,    -1,    -1,    -1,    -1,  2149,
      -1,    -1,    -1,   146,   147,    -1,  2156,  2157,   389,    -1,
      -1,    -1,    -1,    -1,   520,   816,   817,   818,    -1,  1541,
      -1,  1830,    -1,  1545,    -1,   284,  1548,    -1,  2188,  2189,
      -1,   945,    -1,  2118,    -1,    -1,    -1,    -1,    -1,  2149,
      -1,    -1,   956,    -1,    -1,    -1,  2156,  2157,    -1,   192,
      -1,    -1,    -1,    -1,    -1,    -1,  1578,    -1,    -1,    -1,
    1582,    -1,   321,    -1,  1586,    -1,    -1,   573,    -1,    -1,
      -1,    -1,  1165,   874,    -1,    -1,   877,   878,  2237,    -1,
     994,    -1,    -1,    -1,    -1,   999,  1895,    -1,    -1,     3,
      -1,    -1,    -1,  1920,  1903,  1904,    -1,   603,    -1,    -1,
    1622,  1910,    -1,  2188,  2189,    -1,    -1,    -1,    -1,    -1,
    1919,    -1,    -1,    13,    14,    15,    16,    17,    -1,    -1,
    1929,    -1,  1931,    -1,    -1,   384,   158,   159,   160,   161,
     162,   163,   164,   165,   935,  1944,  1050,  1946,  1947,  1948,
      -1,    -1,    -1,   175,    -1,    -1,    -1,   630,    -1,    -1,
     293,    -1,    -1,   185,    -1,    -1,    -1,    -1,   959,    -1,
      -1,   962,   194,   964,    -1,   671,    -1,    13,    14,    15,
      16,    17,    -1,    -1,    -1,    -1,    -1,    -1,   979,    79,
      -1,   324,    -1,  1992,  1417,    -1,    -1,  1996,    -1,    -1,
      -1,  1424,  2001,    -1,    -1,    -1,    -1,  1430,  1431,  1432,
     114,    -1,   116,   117,   118,   119,   120,   121,   122,   123,
     124,   125,    -1,    -1,   697,    -1,    -1,   723,    -1,    -1,
      -1,    -1,  2031,  1024,    -1,    -1,    -1,    -1,    -1,   143,
     130,  1145,    13,    14,    15,    16,    17,    13,    14,    15,
      16,    17,    -1,   143,    -1,   145,    13,    14,    15,    16,
      17,    -1,    -1,    -1,    -1,   169,   170,    -1,   401,    -1,
      -1,  2070,   176,    -1,    -1,    -1,   180,   181,    -1,   169,
      -1,   777,   778,   173,    -1,  2084,    -1,    -1,   192,  2088,
     180,   181,    -1,    -1,    -1,    -1,    -1,    -1,    -1,  2098,
      -1,    -1,    -1,    -1,   437,  2104,    -1,   143,    79,   442,
    1101,    -1,    -1,    -1,  1105,    -1,    -1,    -1,  1109,    -1,
      -1,    -1,    -1,   572,    -1,    -1,    -1,    -1,   801,    -1,
      -1,    -1,  2149,   169,    -1,    -1,    -1,   173,   709,  2156,
    2157,  1245,    -1,    13,   180,   181,   842,   480,    -1,   598,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   831,   130,
    2159,    -1,    -1,    -1,    -1,    -1,  1157,    -1,   841,   842,
      -1,    -1,   143,    -1,   145,    -1,    -1,   143,    -1,    -1,
      -1,    -1,    -1,    -1,   633,    -1,   143,    -1,    -1,    -1,
     863,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   169,  2198,
      -1,    -1,   173,   169,    -1,    -1,    -1,   173,    -1,   180,
     181,  1634,   169,  1636,   180,   181,   173,    -1,    -1,    -1,
      -1,   554,    -1,   180,   181,    95,    -1,   798,    -1,    -1,
      -1,    -1,    -1,   682,    -1,   684,  1659,  2236,    -1,    -1,
    1231,    -1,   575,  2242,   114,  2244,   116,   117,   118,   119,
     120,   121,   122,   123,   124,   125,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,  1255,    -1,  2265,    -1,   941,    -1,
      -1,    -1,    -1,   969,    -1,    -1,    -1,    -1,  2277,   975,
    1384,    -1,    -1,    -1,    -1,    -1,    -1,  2286,    31,    -1,
     623,    -1,    85,    -1,    -1,    38,   629,    -1,    -1,    -1,
      -1,    -1,   635,   999,    -1,    -1,    -1,    -1,  1299,    -1,
     367,  1302,  1303,    -1,    -1,    -1,    -1,    -1,    -1,  1310,
    1311,   114,    -1,   116,   117,   118,   119,   120,   121,   122,
     123,   124,   125,    -1,   783,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,   675,    -1,    -1,    -1,  1337,    -1,  1339,    -1,
      -1,  1342,    -1,   686,  1345,   114,    -1,   100,  1349,   118,
     119,   120,   121,   122,   123,   124,   125,   126,   111,    -1,
      -1,   704,    -1,    -1,    -1,   118,   709,    -1,    -1,    -1,
      -1,   830,    -1,    -1,    -1,    -1,    -1,    -1,    -1,  1380,
      -1,   134,    -1,    -1,    -1,   138,    -1,    -1,    -1,    -1,
      -1,   194,  1393,    -1,    -1,    -1,    -1,    -1,    13,    14,
      15,    16,    17,    -1,   173,    -1,    -1,   750,    -1,  1410,
      -1,    -1,   479,  1527,    -1,    -1,    -1,  1850,   171,    -1,
      -1,   114,   175,   116,   117,   118,   119,   120,   121,   122,
     123,   124,   125,    -1,    -1,    -1,    -1,    -1,   183,    -1,
     185,    -1,    -1,   188,    -1,    -1,    -1,    -1,    -1,   202,
      -1,    -1,    -1,   114,    -1,   200,   201,   118,   119,   120,
     121,   122,   123,   124,   125,   808,    -1,    -1,    -1,    -1,
      -1,    -1,   217,   218,   219,    -1,    -1,    -1,    -1,   172,
     939,   824,    -1,    -1,    13,    14,    15,    16,    17,    -1,
     243,   184,    -1,    -1,   837,    -1,    -1,   250,   251,   114,
     253,   116,   117,   118,   119,   120,   121,   122,   123,   124,
     125,    -1,    -1,    -1,    -1,  2237,   114,   262,   271,    -1,
     118,   119,   120,   121,   122,   123,   124,   125,   143,    -1,
      -1,   284,   285,   992,   287,    -1,    -1,    -1,    -1,  1540,
     293,   294,   287,  1249,    -1,    -1,    -1,    -1,   615,    -1,
    1233,   618,  1011,    -1,   169,   170,    -1,    -1,   173,    -1,
     313,    -1,    -1,    -1,   317,   180,   181,    -1,   321,    -1,
      -1,   324,   170,    -1,    -1,   328,    -1,   192,   331,    -1,
      -1,    -1,    -1,    -1,    -1,   114,    -1,   116,   117,   118,
     119,   120,   121,   122,   123,   124,   125,    -1,  1712,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,  1066,    -1,    -1,
      -1,    -1,    -1,   366,   143,   114,    -1,   116,   117,   118,
     119,   120,   121,   122,   123,   124,   125,  1086,    -1,    -1,
     383,   384,   385,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
     169,   170,   395,    -1,   173,    -1,    -1,    -1,   401,    -1,
      -1,   180,   181,    -1,   407,    -1,    -1,    -1,    -1,    -1,
    1003,    -1,    -1,   192,    -1,    -1,    -1,  1010,    -1,   736,
     169,   170,   425,    -1,    -1,   428,  1677,    -1,    -1,    -1,
      -1,   434,    -1,    -1,   437,   438,   439,   440,    -1,   442,
      -1,    -1,    -1,   192,    -1,   448,    -1,    -1,   451,    -1,
     453,   454,    -1,    -1,    -1,    -1,  1707,    -1,  1051,  1168,
      -1,   464,    -1,    -1,   467,   468,   469,   470,    -1,    -1,
     473,    -1,    -1,    -1,    -1,    -1,    -1,   480,   473,    -1,
     114,  1732,   116,   117,   118,   119,   120,   121,   122,   123,
     124,   125,    -1,    -1,    -1,    -1,  1747,  1748,  1749,    -1,
    1751,  1752,    -1,  1754,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,  1445,  1764,    -1,    -1,   114,   520,   116,   117,
     118,   119,   120,   121,   122,   123,   124,   125,    -1,   524,
     525,   526,   527,   528,   529,   530,   531,   532,   533,   534,
     535,   536,   537,   538,   539,   540,   541,   542,    -1,    -1,
      -1,   554,    -1,    -1,    -1,    -1,   873,   874,    -1,  1515,
     194,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   572,
     573,  1935,   575,   114,    -1,   116,   117,   118,   119,   120,
     121,   122,   123,   124,   125,  1294,  1295,    -1,    -1,    -1,
      -1,    -1,    -1,  1844,    -1,   598,   194,    -1,    -1,    -1,
     603,    -1,   114,  1854,  1855,    -1,   118,   119,   120,   121,
     122,   123,   124,   125,    -1,    -1,  1325,   620,   621,    -1,
     623,   624,    -1,    -1,    -1,    -1,   629,   630,    -1,  1338,
     633,   172,   635,    -1,    -1,    -1,   639,    -1,    -1,    -1,
    1891,    -1,    -1,   646,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,  1244,    -1,    -1,    -1,    -1,    -1,   169,   170,    -1,
      -1,    -1,   979,  2027,    -1,   982,    -1,   670,   671,  1602,
      -1,    -1,   675,    -1,   669,    -1,    -1,   680,  1611,   682,
     192,   684,    -1,   686,    -1,    -1,  1395,   690,    -1,   692,
      -1,    -1,    -1,    -1,   697,   698,    -1,    -1,    -1,    -1,
      -1,   704,    -1,    -1,    -1,  1956,    -1,    -1,    -1,  1665,
      -1,  1962,  1963,  1964,  1647,    -1,    -1,    -1,  1651,  1652,
     723,    -1,    -1,    -1,    -1,    -1,    -1,    -1,  1979,    -1,
      -1,    -1,    -1,    -1,   114,  1668,   116,   117,   118,   119,
     120,   121,   122,   123,   124,   125,    -1,   750,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,   759,    -1,    -1,    -1,
      -1,   114,  1471,   116,   117,   118,   119,   120,   121,   122,
     123,   124,   125,    -1,   777,   778,    -1,  1094,  1371,    -1,
     783,    -1,    -1,    -1,  1101,    -1,    -1,    -1,  1105,    -1,
      -1,    -1,  1109,    -1,  1750,    -1,  2047,  2048,   801,    -1,
      -1,    -1,    -1,    -1,   184,  2056,    -1,    -1,    -1,    -1,
    1743,  2062,  2063,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
    1753,   824,  1755,    -1,   177,  1534,  1535,   830,   831,    -1,
    2081,    -1,    -1,    -1,   837,    -1,    -1,    -1,   841,   842,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   850,   114,    -1,
     116,   854,   118,   119,   120,   121,   122,   123,   124,   125,
     863,    -1,  2113,    -1,   859,    -1,    -1,  2118,    -1,   864,
     873,    -1,    -1,  1190,    -1,  1192,    -1,    79,    -1,    -1,
      -1,    -1,  2133,    -1,    -1,    -1,    -1,   882,    -1,    -1,
     114,    -1,  2143,    -1,   118,   119,   120,   121,   122,   123,
     124,   125,   126,  1448,    -1,    -1,  1499,   131,    -1,   133,
      -1,    -1,   114,    -1,  1459,    -1,   118,   119,   120,   121,
     122,   123,   124,   125,    -1,    -1,    -1,    -1,   130,    -1,
      -1,    -1,    -1,    -1,   929,    -1,   939,    -1,   941,    -1,
      -1,   143,   945,   145,    -1,  1878,   170,    -1,    -1,   173,
    2201,    -1,    -1,   956,   957,    -1,   180,    -1,  2209,    -1,
      13,    14,    15,    16,    17,    -1,   969,   169,   170,    -1,
      -1,    -1,   975,    -1,    -1,    -1,    -1,    -1,   180,   181,
      -1,   984,  1299,    -1,    -1,   988,    -1,  1920,    -1,   992,
     192,   994,  2243,    -1,   997,  2246,   999,    -1,    -1,    -1,
    1003,    -1,    -1,    -1,   999,    -1,    -1,  1010,  1011,  1012,
      -1,    -1,    -1,    -1,    -1,    -1,  2267,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,  1342,    79,    -1,  1345,  1032,
      -1,    -1,  1349,    -1,    -1,    -1,  1039,    -1,    -1,    -1,
      13,    14,    15,    16,    17,    -1,    -1,  1050,  1051,   114,
      -1,   116,   117,   118,   119,   120,   121,   122,   123,   124,
     125,   114,    -1,  1066,    -1,   118,   119,   120,   121,   122,
     123,   124,   125,    -1,    -1,    -1,    -1,   130,    -1,    -1,
      -1,    -1,    -1,  1086,    -1,  1080,    -1,    -1,    -1,    -1,
     143,    -1,   145,  1410,    -1,    -1,    -1,    -1,  1691,    -1,
      -1,   108,    -1,    -1,    -1,   170,    79,    -1,   173,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,   169,   170,    -1,    -1,
      -1,    -1,    -1,    -1,   131,    -1,    31,   180,   181,    -1,
      -1,    -1,  1135,    38,    -1,    -1,  1681,  1682,    -1,   192,
      -1,   114,  1145,   116,   117,   118,   119,   120,   121,   122,
     123,   124,   125,    -1,    -1,    -1,    -1,   130,    -1,    -1,
      -1,    -1,  1165,    -1,    -1,  1168,    -1,  1760,    -1,  1172,
     143,   114,   145,  1176,    -1,   118,   119,   120,   121,   122,
     123,   124,   125,   126,  1179,  1180,  1181,    -1,   131,    -1,
     133,    -1,    -1,  1786,    -1,   100,   169,   170,    18,    -1,
     173,  1196,  1197,    -1,    -1,    -1,   111,   180,   181,    -1,
      -1,    -1,    -1,   118,    -1,    -1,  2149,    -1,    -1,   192,
      -1,    -1,    -1,  2156,  2157,    -1,    -1,   170,    -1,    -1,
    1233,  1226,    -1,   138,    -1,    -1,    -1,   180,    -1,    -1,
      -1,  1244,  1245,    -1,    -1,  1790,  1249,    -1,    68,    69,
      70,    71,  1797,    -1,    -1,    -1,    -1,    -1,  1261,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,   171,    -1,    -1,    -1,
     175,  1274,    -1,    -1,    -1,  1278,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,   291,  1830,    -1,    -1,    -1,    -1,
      -1,  1294,  1295,    -1,   114,    -1,   116,   117,   118,   119,
     120,   121,   122,   123,   124,   125,   126,    -1,    -1,    -1,
      -1,    -1,    -1,  1906,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,   114,  1325,   116,   117,   118,   119,   120,   121,   122,
     123,   124,   125,    -1,  1329,  1338,  1331,    -1,   243,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,   251,    -1,  1351,   356,
     357,    -1,  1355,   173,    -1,    -1,  1359,    -1,  1903,  1904,
      -1,    -1,    -1,    -1,    -1,  1910,    -1,   272,  1371,    -1,
     377,    -1,    -1,    -1,  1919,    -1,    -1,    -1,    -1,   284,
     285,  1384,   287,    -1,  1929,    -1,  1931,    -1,   181,   294,
      -1,    -1,  1395,    -1,    -1,    -1,    -1,    -1,    -1,  1944,
      -1,  1946,  1947,  1948,    -1,   111,    -1,    -1,   313,    -1,
      -1,    -1,   317,    -1,    -1,    -1,   321,    -1,    -1,    -1,
      -1,    -1,    -1,   328,    -1,    -1,   331,    -1,    -1,   436,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,  2030,    -1,    -1,
      -1,    -1,  1445,    -1,    -1,    -1,    -1,  1992,    -1,    -1,
    1445,  1996,   357,    -1,    -1,    -1,  2001,    -1,    -1,    -1,
      -1,   366,    -1,    -1,    -1,    -1,    -1,  1470,  1471,    -1,
      -1,    -1,   377,    -1,    -1,    -1,    -1,   382,   383,   384,
     385,     4,     5,     6,     7,     8,     9,    10,    11,    12,
     395,    -1,    -1,    -1,    -1,    -1,  1499,  1500,    -1,    -1,
      -1,    -1,   407,    -1,    -1,    -1,   411,    -1,    -1,    -1,
      -1,   416,  1515,    -1,    -1,    -1,   421,    13,    14,    15,
      16,    17,    -1,   428,  1527,  2070,    -1,    -1,    -1,   434,
      -1,  1534,  1535,   438,   439,    -1,    -1,    -1,  1541,  2084,
      -1,    -1,  1545,  2088,   114,  1548,   553,    -1,   118,   119,
     120,   121,   122,   123,   124,   125,   126,    -1,    -1,  2104,
      -1,   131,    -1,   133,    -1,   470,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,  1578,    -1,    -1,   284,  1582,
      -1,   287,    -1,  1586,    -1,    -1,    -1,   114,   294,   116,
     117,   118,   119,   120,   121,   122,   123,   124,   125,  1602,
     170,    -1,    -1,   173,    -1,    -1,    -1,   313,  1611,    -1,
     180,   317,    -1,    -1,  2159,   321,    -1,  1620,   114,  1622,
     116,   117,   118,   119,   120,   121,   122,   123,   124,   125,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   646,
      -1,    -1,    -1,   650,  1647,    -1,   173,   143,  1651,  1652,
    1967,    -1,    -1,  2198,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,  1665,    -1,    -1,  1668,    -1,   572,   573,    -1,
      -1,    -1,    -1,   169,   170,    -1,    -1,    -1,   384,    -1,
      -1,    -1,    -1,    -1,   180,   181,    -1,    -1,  1691,    -1,
      -1,  2236,    -1,   598,    -1,    -1,   192,  2242,    -1,  2244,
      -1,    -1,  1705,    -1,    -1,    -1,    -1,    -1,    -1,  1712,
      -1,    -1,  2029,  1708,    -1,    -1,   621,    -1,    -1,   624,
    2265,    -1,   729,    -1,   731,   630,    -1,    -1,   633,    -1,
      -1,    -1,    -1,   439,   639,    -1,   743,   744,  2055,  2056,
    1743,   646,    -1,    -1,    -1,   650,    -1,  1750,    -1,    -1,
    1753,    -1,  1755,    -1,    -1,    -1,    -1,  1760,    -1,    64,
      -1,   768,   769,   770,   470,   670,   671,    72,    73,    74,
      75,    -1,   677,    -1,    -1,   782,    -1,   682,    -1,   684,
      -1,    -1,    -1,  1786,  1787,   690,    -1,   692,    -1,    79,
      -1,    -1,   697,   698,    -1,    -1,    -1,    -1,    -1,    -1,
    2117,  2118,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   114,
      -1,   116,   117,   118,   119,   120,   121,   122,   123,   124,
     125,    -1,    -1,  2140,   114,    -1,   116,   117,   118,   119,
     120,   121,   122,   123,   124,   125,  1831,    -1,    -1,   114,
     130,    -1,    -1,   118,   119,   120,   121,   122,   123,   124,
     125,   126,    -1,   143,   759,   145,   131,    -1,   133,    -1,
      -1,    -1,    -1,    -1,   769,    -1,   572,   573,   173,    -1,
      -1,  2188,    -1,    -1,    -1,  1878,    -1,    -1,   783,   169,
     170,    -1,    -1,   173,  2201,    -1,   191,    -1,  2205,    -1,
     180,   181,   598,    -1,    -1,   170,   801,    -1,   173,    -1,
      -1,    -1,   192,  1906,    -1,   180,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,  1917,   621,    -1,  1920,   624,    -1,
      -1,    -1,    -1,    -1,    -1,   830,   831,   633,    -1,    -1,
      -1,    -1,  1935,   639,   114,    -1,   841,    -1,   118,   119,
     120,   121,   122,   123,   124,   125,    -1,    -1,    -1,   854,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   863,    31,
      -1,    -1,    -1,   143,   670,   671,    38,    -1,   873,   874,
      -1,   114,    -1,   116,   117,   118,   119,   120,   121,   122,
     123,   124,   125,    -1,   690,    -1,   692,    -1,    -1,   169,
     170,    -1,   698,  1988,    -1,    -1,    -1,    -1,    -1,    -1,
     180,   181,    -1,  2006,  2007,  1012,    -1,    -1,    -1,    -1,
      -1,    -1,   192,    -1,    -1,    -1,    -1,  1024,    79,  1026,
      -1,  1028,    -1,    -1,  2027,    -1,    -1,  2030,   100,   172,
      -1,    -1,    -1,    -1,   939,    -1,   941,    -1,    -1,   111,
     945,    -1,  2037,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,   956,   957,   114,   959,   116,   117,   118,   119,   120,
     121,   122,   123,   124,   125,    -1,   138,    -1,    -1,   130,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   783,    -1,   984,
      -1,    -1,    -1,   988,   145,    -1,    -1,   992,    -1,   994,
      -1,    -1,   997,    -1,   999,  2098,    -1,    -1,    79,   171,
      -1,    -1,    -1,    -1,    -1,    -1,  1011,  1012,   169,   170,
    1117,    -1,    -1,    -1,    -1,    -1,    -1,    -1,  1023,    -1,
    2115,    -1,    -1,  1130,    -1,  1132,  1133,  1032,    -1,    -1,
      -1,   192,    -1,   114,  1039,   116,   117,   118,   119,   120,
     121,   122,   123,   124,   125,  1050,  2149,    -1,   854,   130,
      -1,    -1,    -1,  2156,  2157,  2150,    -1,  2152,    -1,    -1,
      -1,  1066,   143,    -1,   145,   114,    -1,   116,   117,   118,
     119,   120,   121,   122,   123,   124,   125,    -1,    -1,   251,
      -1,  1086,    -1,    -1,    -1,    -1,    -1,    -1,   169,   170,
      -1,    -1,    -1,    -1,   143,    -1,    -1,  2192,    -1,   180,
     181,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,   192,   284,    -1,    -1,   287,    -1,    -1,    -1,    -1,
     169,   170,   294,    -1,   173,    -1,    -1,    -1,    -1,    -1,
    1135,   180,   181,    -1,  2237,    -1,  1243,    -1,    -1,   945,
    1145,   313,    -1,   192,   193,   317,    -1,    -1,    -1,   321,
     956,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
    1165,    -1,    -1,  1168,    -1,    -1,    -1,  1172,   108,    13,
      14,    15,    16,    17,    -1,  2270,    -1,    -1,   118,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   994,    -1,
      -1,   997,    -1,   999,   366,    -1,    -1,    -1,    -1,    -1,
      -1,  1308,    -1,    -1,    -1,   108,    -1,    -1,  1315,    -1,
    1317,   114,   384,   116,   117,   118,   119,   120,   121,   122,
     123,   124,   125,   395,    -1,    -1,    -1,    -1,  1233,    -1,
      -1,    -1,    -1,    -1,    -1,   407,    -1,    -1,    -1,   411,
    1245,    -1,    -1,    -1,  1050,    -1,    -1,    -1,    -1,    -1,
      -1,     1,    -1,    -1,    -1,    -1,   428,    -1,    -1,    -1,
      -1,    -1,   434,    -1,    -1,    -1,   438,   439,    -1,  1274,
     114,    -1,    -1,  1278,   118,   119,   120,   121,   122,   123,
     124,   125,    -1,    -1,    -1,    -1,    -1,    -1,    -1,  1294,
    1295,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   470,   143,
      -1,  1306,    -1,    -1,    -1,    55,    -1,    -1,    58,    -1,
      60,    61,  1317,    63,    -1,    -1,    -1,    -1,    -1,    -1,
    1325,    -1,    -1,    -1,    -1,   169,   170,    -1,    -1,    -1,
      80,   271,   272,  1338,    -1,    -1,   180,   181,    -1,  1145,
      -1,    -1,    -1,    -1,    -1,    -1,  1351,   287,   192,    -1,
    1355,    -1,    -1,    -1,  1359,    -1,    -1,    -1,    -1,    -1,
     110,   111,   112,    -1,   114,   115,   116,   117,   118,   119,
     120,   121,   122,   123,   124,   125,   126,   127,   128,  1384,
      -1,   131,   132,   133,    -1,   135,   136,    -1,    -1,    -1,
    1395,    -1,    -1,   143,    -1,    -1,    -1,    -1,    -1,    -1,
     572,   573,    -1,    -1,   114,  1512,   116,   117,   118,   119,
     120,   121,   122,   123,   124,   125,   356,   357,    -1,   169,
      -1,    -1,   172,   173,    -1,    -1,   598,    -1,    -1,   179,
     180,   181,   182,   183,   184,   185,    -1,    -1,    -1,  1245,
    1445,    -1,   382,    -1,    -1,   385,    -1,    -1,    -1,   621,
      -1,    -1,   624,  1560,  1561,  1562,  1563,    -1,    -1,   169,
      -1,   633,    -1,    -1,    -1,    -1,  1471,   639,    -1,    -1,
      -1,    -1,    -1,   114,   646,   116,   117,   118,   119,   120,
     121,   122,   123,   124,   125,    -1,    -1,    -1,   428,    -1,
      -1,    -1,    -1,    -1,    -1,  1500,    -1,    -1,   670,   671,
     440,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   448,    -1,
     682,    -1,   684,    -1,   454,    -1,    -1,    -1,   690,    -1,
     692,    -1,  1527,    -1,    -1,    -1,   698,    -1,   169,  1534,
    1535,    -1,    -1,   473,    -1,    -1,  1541,    -1,    -1,    -1,
    1545,    -1,    -1,  1548,    -1,    -1,    -1,   114,    -1,   116,
     117,   118,   119,   120,   121,   122,   123,   124,   125,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    13,    14,
      15,    16,    17,  1578,    -1,    -1,   143,  1582,  1384,    -1,
      -1,  1586,    -1,    -1,    -1,    -1,    -1,   759,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,  1602,    -1,    -1,
      -1,    31,   169,   170,    -1,    -1,  1611,    -1,    38,   176,
      -1,   783,    -1,   180,   181,    -1,    -1,  1622,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,   192,    -1,    -1,    -1,   801,
      -1,    -1,    -1,   573,    79,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,  1647,    -1,    -1,    -1,  1651,  1652,    -1,    -1,
      -1,    -1,  1759,    -1,    -1,    -1,    -1,    -1,   830,    -1,
      -1,    -1,    -1,  1668,    -1,  1471,    -1,    -1,    -1,   114,
     100,   116,   117,   118,   119,   120,   121,   122,   123,   124,
     125,   111,   854,    -1,    -1,   130,   147,   148,   149,   150,
     151,   152,   153,   154,   155,   156,   157,    -1,   143,    -1,
     145,   873,    -1,    -1,    -1,   166,   646,  1712,   138,   114,
     650,   116,   117,   118,   119,   120,   121,   122,   123,   124,
     125,  1527,    -1,    -1,   169,   170,    -1,    -1,   173,    -1,
      -1,    -1,   193,    -1,    -1,   180,   181,    -1,  1743,    -1,
      -1,   171,    -1,    -1,    -1,    -1,    -1,   192,  1753,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      79,    -1,    -1,    -1,    -1,    -1,    -1,   939,    -1,   941,
    1877,    -1,  1879,   945,    -1,    -1,    -1,  1884,    -1,  1886,
      -1,    -1,  1787,   723,   956,   957,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,   114,    -1,   116,   117,   118,
     119,   120,   121,   122,   123,   124,   125,    -1,    -1,    -1,
      -1,   130,   984,    -1,    -1,    -1,   988,    -1,    -1,   759,
     992,   251,   994,    -1,   143,   997,   145,   999,   768,   769,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   777,   778,  1011,
    1012,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
     169,   170,    -1,    -1,   284,    -1,    -1,   287,    -1,    -1,
    1032,   180,   181,    -1,   294,    -1,  1973,  1039,    -1,  1976,
    1977,    -1,    -1,   192,    -1,    -1,    -1,    -1,  1050,    -1,
      -1,  1886,    -1,   313,    -1,    -1,    -1,   317,    -1,    -1,
      -1,   321,    -1,    -1,  1066,    -1,    -1,    -1,    -1,    -1,
      79,    -1,    -1,    -1,    -1,    -1,  1712,    -1,    -1,    -1,
      -1,    -1,  1917,    -1,  1086,  1920,    -1,    -1,    -1,    -1,
      -1,    -1,  2029,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
    1935,    -1,    -1,   873,   874,   114,   366,   116,   117,   118,
     119,   120,   121,   122,   123,   124,   125,    -1,    -1,    -1,
      -1,   130,    -1,    -1,   384,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,  2069,  1135,   143,   395,   145,    -1,    -1,    -1,
      -1,    -1,    -1,  1145,    -1,    -1,   114,   407,   116,   117,
     118,   119,   120,   121,   122,   123,   124,   125,    -1,    -1,
     169,   170,    -1,  1165,    -1,    -1,  1168,    -1,   428,    -1,
    1172,   180,   181,    -1,   434,   143,    -1,    -1,   438,   439,
    2117,  2118,    -1,   192,    -1,    -1,    -1,   957,    -1,    -1,
      -1,    -1,  2027,    -1,    -1,    79,    -1,    -1,    -1,   969,
      -1,   169,   170,    -1,    -1,   975,    -1,    -1,    -1,    -1,
     470,    -1,   180,   181,   984,    -1,    -1,    -1,   988,    -1,
      -1,  2056,    -1,    -1,   192,    -1,    -1,    -1,    -1,    -1,
     114,  1233,   116,   117,   118,   119,   120,   121,   122,   123,
     124,   125,  1012,  1245,    -1,    -1,   130,    -1,    -1,    -1,
      -1,  2188,  2189,    -1,    -1,    -1,    -1,    -1,    -1,   143,
      -1,   145,  1032,    -1,    -1,    -1,    -1,    -1,    -1,  1039,
      -1,    -1,  1274,    -1,    -1,    -1,  1278,    -1,    -1,    -1,
      -1,    -1,    -1,  2118,    -1,   169,   170,    -1,    -1,    -1,
      -1,    -1,  1294,  1295,    -1,    -1,   180,   181,    -1,  1935,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   192,    -1,
      -1,    -1,   572,   573,  2149,    -1,    -1,    -1,    -1,    -1,
      -1,  2156,  2157,  1325,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,  1338,    -1,   598,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,  1351,
      -1,    -1,    -1,  1355,    -1,    -1,    -1,  1359,    -1,    -1,
      -1,   621,    -1,    -1,   624,  1135,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,   633,    -1,    -1,    -1,    -1,    -1,   639,
      -1,    -1,  1384,    -1,    -1,    -1,   646,    -1,    -1,    -1,
      -1,  2027,    -1,  1395,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,  2237,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
     670,   671,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,   682,    -1,   684,    -1,    -1,    -1,    -1,    -1,
     690,    -1,   692,    -1,    -1,    -1,    -1,    -1,   698,    -1,
      -1,    -1,    -1,  1445,    -1,    -1,    -1,    13,    14,    15,
      16,    17,    -1,    -1,   112,    -1,   114,   115,   116,   117,
     118,   119,   120,   121,   122,   123,   124,   125,    -1,  1471,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,  1249,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,  1500,   759,
      -1,    -1,    -1,    -1,  1274,    -1,    -1,    -1,  1278,    -1,
      -1,   169,    -1,    79,   172,   173,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,   783,    -1,  1527,    13,    14,    15,    16,
      17,    -1,  1534,  1535,    -1,    -1,    -1,    -1,    -1,  1541,
      -1,   801,    -1,  1545,    -1,    -1,  1548,  1317,   114,    -1,
     116,   117,   118,   119,   120,   121,   122,   123,   124,   125,
      -1,    -1,    -1,    -1,   130,    -1,    -1,    -1,    -1,    -1,
     830,    -1,    -1,    -1,    -1,    -1,  1578,   143,    -1,   145,
    1582,  1351,    -1,    -1,  1586,  1355,    -1,    -1,    -1,  1359,
      -1,    -1,    79,    -1,   854,    -1,    -1,    -1,    -1,    -1,
    1602,    -1,    -1,   169,   170,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,   873,   180,   181,    -1,    -1,    -1,    -1,
    1622,    -1,    -1,    -1,    -1,    -1,   192,   114,    -1,   116,
     117,   118,   119,   120,   121,   122,   123,   124,   125,    -1,
      -1,    -1,    -1,   130,    -1,  1647,    -1,    -1,    -1,  1651,
    1652,    -1,    -1,    -1,    -1,    -1,   143,    -1,   145,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,  1668,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   939,
      -1,   941,   169,   170,    -1,   945,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,   180,   181,    -1,   956,   957,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,   192,    -1,    -1,    -1,    -1,
    1712,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,   984,    -1,    -1,    -1,   988,    -1,
      -1,    -1,   992,    -1,   994,    -1,    -1,   997,    -1,   999,
      -1,  1743,    -1,    -1,    -1,  1515,    -1,    -1,    -1,    -1,
      -1,  1011,  1012,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,  1541,  1032,    -1,    -1,  1545,    -1,    -1,  1548,  1039,
      -1,    -1,    -1,    -1,    -1,  1787,    -1,    -1,    -1,    -1,
    1050,    31,    -1,    -1,    -1,    -1,    -1,    -1,    38,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,  1066,    -1,  1578,    -1,
      -1,    -1,  1582,    -1,    -1,    -1,  1586,    -1,    -1,    -1,
      13,    14,    15,    16,    17,    -1,  1086,    -1,    -1,    -1,
      -1,    -1,    -1,   114,    -1,   116,   117,   118,   119,   120,
     121,   122,   123,   124,   125,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,  1622,    13,    14,    15,    16,    17,    -1,    -1,
     100,    -1,   143,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,   111,    -1,    -1,    -1,  1135,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,  1145,    79,    -1,   169,   170,
      -1,    -1,   173,    -1,   134,  1665,    -1,    -1,   138,   180,
     181,    -1,    -1,    -1,    -1,  1165,    -1,    -1,  1168,    -1,
      -1,   192,  1172,    -1,    -1,    -1,    -1,    -1,  1920,    -1,
      -1,   114,    -1,   116,   117,   118,   119,   120,   121,   122,
     123,   124,   125,  1935,    -1,    -1,    -1,   130,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    31,    -1,    -1,    -1,
     143,    -1,   145,    38,   114,    -1,   116,   117,   118,   119,
     120,   121,   122,   123,   124,   125,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,  1233,    -1,    -1,   169,   170,    -1,    -1,
    1750,    -1,    -1,   143,    -1,  1245,    -1,   180,   181,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   192,
      -1,    -1,    -1,   243,    -1,    -1,    -1,    -1,    -1,   169,
     170,    -1,    -1,    -1,  1274,   100,    -1,    -1,  1278,    -1,
     180,   181,    -1,   108,    -1,  2027,   111,    -1,    -1,    -1,
      -1,    -1,   192,   118,  1294,  1295,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,   284,    -1,   131,    -1,    -1,   134,
      -1,    -1,    -1,   138,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,  1325,    13,    14,    15,    16,
      17,    -1,    -1,    -1,    -1,    -1,    -1,    -1,  1338,    -1,
      -1,   321,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
     175,  1351,    -1,    -1,    -1,  1355,    -1,    -1,    -1,  1359,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,  1884,    -1,  1886,   202,    -1,    -1,
      -1,    -1,    -1,    -1,  1384,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    79,    -1,    -1,  1395,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,   384,    -1,    -1,  2149,    -1,    -1,
      -1,    -1,    -1,    -1,  2156,  2157,    -1,    -1,   243,    -1,
      -1,   401,    -1,    -1,    -1,    -1,   251,   114,    -1,   116,
     117,   118,   119,   120,   121,   122,   123,   124,   125,    -1,
      -1,    -1,    -1,   130,    -1,  1445,   271,   272,   273,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,   143,    -1,   145,   284,
     285,    -1,   287,    -1,    -1,    -1,   291,    -1,   293,    -1,
      -1,  1471,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,   169,   170,    -1,    -1,    -1,    -1,   313,    -1,
      -1,    -1,   317,   180,   181,  2237,   321,    -1,    -1,   324,
    1500,    -1,    -1,   328,    -1,   192,   331,    -1,    -1,    -1,
      -1,    -1,    -1,   114,    -1,   116,   117,   118,   119,   120,
     121,   122,   123,   124,   125,    -1,    -1,  1527,    -1,    -1,
      -1,   356,   357,    -1,  1534,  1535,    -1,    -1,    -1,    -1,
      -1,  1541,   143,    -1,    -1,  1545,    -1,    -1,  1548,    -1,
      -1,    -1,   377,    -1,    -1,    -1,    -1,    -1,    -1,   384,
     385,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   169,   170,
      -1,    -1,    -1,    -1,   554,    -1,   401,    -1,  1578,   180,
     181,    -1,  1582,    -1,    -1,    -1,  1586,    -1,    -1,    -1,
      -1,   192,   572,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,  1602,    -1,    -1,    -1,    -1,  2117,  2118,    -1,
      -1,   436,    -1,    -1,   439,   440,    -1,   442,   598,    -1,
      -1,    -1,  1622,   448,    -1,    -1,   451,    -1,   453,   454,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   464,
      -1,    -1,   467,   468,   469,   470,    -1,  1647,   473,    -1,
      -1,  1651,  1652,   633,   479,   480,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,  1668,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   103,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,   520,    -1,    -1,    -1,    -1,
      -1,    -1,   682,    -1,   684,    -1,    -1,    -1,    -1,    -1,
     134,    -1,  1712,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,   146,    -1,   148,    -1,   150,  2237,   553,   554,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,  1743,    -1,    -1,    -1,   572,   573,   574,
     575,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   192,    -1,
      -1,    -1,    -1,   598,    -1,    -1,    -1,    -1,   603,    -1,
     605,   606,    -1,    -1,    -1,    -1,    -1,  1787,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,   621,    -1,   623,    -1,
      -1,    -1,    -1,   783,   629,   630,    -1,    -1,   633,    -1,
     635,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,   646,    -1,    -1,    -1,   650,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,   670,   671,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   682,    -1,   684,
      -1,   686,    -1,    -1,    -1,   690,    -1,   692,    -1,   293,
      -1,    -1,   697,   698,    -1,   299,    -1,   301,    -1,    -1,
      -1,    -1,    -1,    -1,    13,    14,    15,    16,    17,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   723,    -1,
     324,    -1,   326,   327,   729,    -1,   731,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,  1917,   743,   744,
    1920,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,  1935,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,   768,   769,   770,    -1,    -1,    -1,    -1,
      -1,    -1,   777,   778,    -1,    -1,    -1,   782,   783,   939,
      -1,   941,    -1,    -1,    -1,   945,    -1,    -1,    13,    14,
      15,    16,    17,    -1,    -1,    -1,    -1,   401,    -1,   403,
     404,    -1,    -1,    -1,    -1,   114,    -1,   116,   117,   118,
     119,   120,   121,   122,   123,   124,   125,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,   992,   437,   143,    -1,    -1,   842,   442,    -1,
      -1,    -1,    -1,    -1,    -1,   850,    -1,  2027,    -1,   854,
      -1,  1011,    -1,    -1,    -1,    -1,    -1,    -1,   863,    -1,
     169,   170,    -1,    -1,    -1,    -1,    -1,    -1,   873,   874,
      -1,   180,   181,    -1,    -1,    -1,   480,    -1,    -1,    -1,
      -1,    -1,    -1,   192,    -1,    -1,    -1,    -1,    -1,   114,
      -1,   116,   117,   118,   119,   120,   121,   122,   123,   124,
     125,    -1,    -1,    -1,    -1,    -1,  1066,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   143,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,  1086,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,   939,    -1,   941,    -1,    -1,    -1,
     945,    -1,    -1,    -1,   169,   170,    -1,    -1,    -1,    -1,
     554,   956,   957,    -1,   959,   180,   181,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,   969,    -1,    -1,   192,    -1,  2149,
     975,   575,    -1,   577,   578,    -1,  2156,  2157,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,  1145,    -1,   992,    -1,   994,
      -1,    -1,   997,    -1,   999,    -1,    -1,    -1,    -1,    -1,
      -1,   605,    -1,    -1,    -1,    -1,  1011,  1012,  1168,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   623,
      -1,  1026,    -1,  1028,    -1,   629,    -1,    -1,    -1,    -1,
      -1,   635,    -1,   637,   638,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,  1050,  1051,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,  2237,    -1,    -1,
      -1,  1066,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,   675,   676,  1233,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,  1086,   686,    -1,  1244,  1245,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
     704,    -1,    -1,    -1,    -1,   709,    -1,    -1,    -1,    -1,
      -1,    -1,  1117,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,  1130,    -1,  1132,  1133,    -1,
      -1,    -1,    -1,    -1,  1294,  1295,    -1,    -1,    -1,   743,
    1145,    -1,    31,    -1,    -1,    -1,    -1,    -1,    -1,    38,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
    1165,    -1,    -1,  1168,    -1,  1325,   770,    -1,    -1,    -1,
      -1,  1176,    -1,    -1,    -1,    -1,   780,    -1,  1338,    -1,
      -1,    -1,    -1,    -1,    -1,  1190,    -1,  1192,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,   808,    -1,    -1,   811,   812,    -1,
      -1,   100,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
     824,    -1,    -1,    -1,  1384,    -1,    -1,    -1,  1233,   118,
      -1,    -1,    -1,   837,    -1,    -1,    -1,    -1,  1243,  1244,
    1245,    -1,    -1,    -1,  1249,    -1,    -1,    -1,    -1,   138,
      -1,  1256,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,  1445,    -1,    -1,    -1,  1294,
    1295,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
    1315,  1471,  1317,   202,    -1,    -1,    -1,    -1,    -1,    -1,
    1325,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,  1338,    -1,    -1,    -1,    -1,    -1,  1499,
    1500,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,   243,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,  1527,    -1,    -1,
      -1,    -1,    -1,    -1,  1534,  1535,    -1,    -1,    -1,  1384,
      -1,    -1,   271,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,  1400,   285,    -1,    -1,  1003,
      -1,    -1,   291,    -1,    -1,    -1,  1010,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,  1026,    -1,    -1,    -1,    -1,    -1,   317,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
    1445,    -1,  1602,    -1,    -1,    -1,    -1,  1051,    -1,    -1,
      -1,    -1,  1056,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,  1470,  1471,    -1,    -1,    -1,
      -1,   360,    -1,    -1,    -1,    -1,    -1,    -1,   367,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,  1647,    -1,    -1,
      -1,  1651,  1652,    -1,  1499,  1500,   385,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,  1512,  1668,    -1,
    1515,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,  1527,    -1,    -1,    -1,    -1,    -1,  1132,  1534,
    1535,  1691,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,   440,  1712,    -1,    -1,  1560,    -1,  1562,  1563,   448,
      -1,    -1,   451,    -1,   453,   454,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,   464,    -1,    -1,   467,   468,
     469,    -1,    -1,  1743,   473,    -1,  1190,    -1,    -1,    -1,
     479,    -1,    -1,    -1,    -1,    -1,    -1,  1602,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,  1611,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,  1620,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,  1786,  1787,    -1,    -1,
      -1,   520,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
    1244,    -1,  1647,    -1,    -1,    -1,  1651,  1652,    -1,    -1,
      -1,    -1,  1256,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
    1665,    -1,    -1,  1668,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,     5,   574,  1691,    -1,    -1,    -1,
      -1,    -1,    13,    14,    15,    16,    17,    -1,    -1,    -1,
      -1,    -1,    -1,  1307,    -1,    -1,    -1,  1712,    -1,    -1,
      -1,    -1,    -1,    -1,   603,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,   615,   616,    -1,   618,
     619,    -1,   621,    -1,    55,    -1,    -1,    58,  1743,    60,
      61,    -1,    63,    -1,    -1,  1750,  1906,    -1,    -1,    -1,
    1755,    -1,    -1,    -1,  1759,  1760,    -1,   646,    -1,    80,
    1920,   650,   651,    -1,    -1,    -1,    -1,    -1,   657,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   667,    -1,
      -1,  1786,  1787,    -1,    -1,    -1,    -1,    -1,    -1,   110,
     111,   112,    -1,   114,   115,   116,   117,   118,   119,   120,
     121,   122,   123,   124,   125,   126,   127,   128,   697,    -1,
     131,   132,   133,    -1,   135,   136,    -1,    -1,    -1,    -1,
      -1,    -1,   143,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,   723,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,   732,    -1,    -1,    -1,   736,   169,    -1,
      -1,   172,   173,    -1,    -1,    -1,    -1,    -1,   179,   180,
     181,   182,   183,   184,   185,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,  1877,  1878,  1879,    -1,    -1,    -1,    -1,  1884,
      -1,  1886,    -1,   772,    -1,    -1,    -1,    -1,   777,   778,
      -1,    -1,    -1,    -1,    -1,  1499,    -1,    -1,    -1,    -1,
      -1,  1906,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,  1920,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
    1935,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,   842,    -1,    -1,    -1,    -1,  1562,    -1,
      -1,   850,  1967,    -1,    -1,    -1,    -1,    -1,  1973,    -1,
      -1,  1976,  1977,    -1,   863,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,   873,   874,    -1,    -1,    -1,  2149,
      -1,    -1,    -1,    -1,    -1,    -1,  2156,  2157,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,  2027,    -1,  2029,  2030,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
    2055,  2056,   941,    -1,    -1,    -1,   945,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,  2069,    -1,    -1,   956,   957,    -1,
     959,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
     969,    -1,    -1,    -1,    -1,    -1,   975,  1691,    -1,    -1,
     979,   980,    -1,   982,   983,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,  2117,  2118,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,  1012,    31,  1014,    -1,    -1,    -1,    -1,
      -1,    38,    -1,    -1,    -1,  2140,    -1,  1026,    -1,    -1,
      -1,    -1,    -1,    -1,  2149,    -1,    -1,    -1,    -1,    -1,
      -1,  2156,  2157,    -1,    -1,    -1,  1760,    -1,    -1,    -1,
      -1,  1050,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,  1786,  2188,  2189,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,   100,    -1,    -1,    -1,    -1,    -1,    -1,
    2205,  1090,    -1,    -1,    -1,  1094,    -1,    -1,    -1,    -1,
      -1,   118,  1101,  1102,    -1,    -1,  1105,  1106,    -1,    -1,
    1109,  1110,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
    1119,   138,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
     147,    -1,  1131,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,  1145,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,   171,    -1,    -1,    -1,   175,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,  1176,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,   202,    -1,    -1,    -1,    -1,
      -1,  1190,  1906,  1192,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    31,    -1,    -1,   243,    -1,    -1,    -1,
      38,    -1,    -1,    -1,  1233,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,  1245,    -1,    -1,    -1,
    1249,    -1,    -1,    -1,   271,    -1,    -1,  1256,    -1,    -1,
      -1,    -1,  1976,    -1,    -1,    -1,    -1,    -1,   285,    -1,
      -1,    -1,    -1,    -1,    -1,   202,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,   100,  2007,  2008,    -1,    -1,    -1,    -1,    -1,
    1299,  1300,    -1,  1302,  1303,  1304,    -1,    -1,    -1,    -1,
     118,   328,    -1,    -1,   331,    -1,  2030,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
     138,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,  1342,  1343,    -1,  1345,  1346,    -1,   366,
    1349,  1350,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,   171,    -1,    -1,   383,   175,   385,    -1,
      -1,    -1,    -1,    -1,   391,  1374,    -1,    -1,   395,    -1,
      -1,    -1,    -1,    -1,    -1,  1384,    -1,    -1,    -1,    -1,
     407,    -1,    -1,    -1,   202,    -1,    -1,    -1,    -1,    -1,
      -1,  1400,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,  1410,  1411,    -1,    -1,    -1,    -1,   434,    -1,    -1,
      -1,   438,    -1,   440,    -1,    -1,  2140,    -1,    -1,    -1,
      -1,   448,    -1,    -1,   451,   243,   453,   454,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,  1445,   464,    -1,    -1,
     467,   468,   469,    -1,    -1,    -1,   473,    -1,    -1,    -1,
      -1,    -1,    -1,   271,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,  1470,    -1,    -1,  2188,    -1,    -1,   285,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,  1500,    -1,   520,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,  1515,    -1,    -1,    -1,
     328,   448,    -1,   331,   451,    -1,    -1,    -1,  1527,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   464,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   366,    -1,
      -1,   488,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,   383,    -1,   385,    -1,    -1,
      -1,    -1,    -1,   391,    -1,    -1,   603,   395,    -1,    -1,
      -1,    -1,    -1,   520,    -1,    -1,    -1,    -1,    -1,   407,
      -1,    -1,    -1,  1602,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,  1611,   630,    -1,    -1,   543,    -1,    -1,    -1,
      -1,  1620,    -1,    -1,    -1,    -1,   434,    -1,    -1,    -1,
     438,    -1,   440,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
     448,    -1,    -1,   451,    -1,   453,   454,    -1,  1647,    -1,
      -1,    -1,  1651,  1652,    -1,    -1,   464,    -1,    -1,   467,
     468,   469,    -1,    -1,    -1,   473,  1665,    -1,    -1,  1668,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
     697,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,   723,    -1,    -1,    -1,
      -1,    -1,   520,  1712,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,  1743,    -1,    -1,    -1,    -1,    -1,
      -1,  1750,    -1,    -1,    -1,    -1,  1755,    -1,    -1,    -1,
     777,   778,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,   801,    -1,    -1,    -1,  1787,    -1,
      -1,    -1,    -1,    -1,    -1,   603,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,   831,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,   630,    -1,   841,   842,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,   850,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,   863,    -1,    -1,    -1,
     777,   778,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    31,    -1,    -1,    -1,
      -1,    -1,    -1,    38,    -1,    -1,    -1,    -1,    -1,  1878,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   697,
      -1,    -1,  1891,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,   723,    -1,    -1,    -1,    -1,
      -1,  1920,    -1,    -1,   941,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,   100,  1935,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,   969,   118,    -1,    -1,    -1,    -1,   975,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,  1967,   777,
     778,    -1,    -1,   138,    -1,  1974,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,   801,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,   171,    -1,    -1,    -1,
     175,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,   831,    -1,    -1,    -1,    -1,  2027,    -1,
    2029,    -1,    -1,   841,   842,    -1,    -1,   202,    -1,    -1,
      -1,    -1,   850,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,   863,  2055,  2056,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,  2068,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   243,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,   271,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,  2117,  2118,
     285,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,   941,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,  2140,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
    2149,    -1,    -1,    -1,    -1,    -1,    -1,  2156,  2157,  1176,
      -1,   969,    -1,   328,    -1,    -1,   331,   975,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,  2188,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,   366,  2201,  2202,    -1,    -1,  2205,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,  1233,    -1,   383,    -1,
     385,    -1,    -1,    -1,    -1,    -1,   391,    -1,    -1,    -1,
     395,    -1,  1249,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,   407,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   434,
      -1,    -1,    -1,   438,    -1,   440,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,   448,    -1,    -1,   451,    -1,   453,   454,
      -1,    -1,     1,    -1,    -1,    -1,    -1,    -1,    -1,   464,
      -1,    -1,   467,   468,   469,    -1,    -1,    -1,   473,    18,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    55,    -1,    -1,    58,
      -1,    60,    61,    -1,    63,   520,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,  1176,    78,
      79,    80,    81,    -1,    83,    84,    85,    86,    87,    88,
      89,    90,    91,    92,    -1,    94,    95,    96,    97,    98,
      99,   100,   101,   102,   103,   104,   105,   106,    -1,   108,
      -1,   110,   111,   112,    -1,   114,   115,   116,   117,   118,
     119,   120,   121,   122,   123,   124,   125,   126,   127,   128,
     129,   130,   131,   132,   133,  1233,   135,   136,  1445,    -1,
      -1,    -1,    -1,    -1,   143,    -1,   145,    -1,   603,    -1,
    1367,  1249,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,  1470,    -1,    -1,    -1,    -1,    -1,   168,
     169,    -1,    -1,   172,   173,   630,    -1,    -1,   177,    -1,
     179,   180,   181,   182,   183,   184,   185,    -1,    -1,    -1,
      -1,    -1,    -1,  1500,    -1,   194,    -1,    -1,    -1,    -1,
      13,    14,    15,    16,    17,    -1,    -1,    20,  1515,    22,
      23,    24,    25,    26,    27,    28,    29,    30,    31,    32,
      33,    34,    35,    36,    37,    38,    39,    40,    41,    42,
      43,    44,    45,    46,    47,    48,    49,    50,    51,    52,
      53,    54,   697,    56,    57,    -1,    59,    -1,    -1,    62,
      -1,    -1,    -1,  1470,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    79,    -1,   723,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,  1602,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,  1611,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,  1620,    -1,    -1,    -1,   130,    -1,    -1,
      -1,    -1,   777,   778,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,   145,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
    1647,    -1,    -1,    -1,  1651,  1652,   801,  1445,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,  1665,    -1,
      -1,  1668,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,  1470,    -1,    -1,    -1,   831,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,   841,   842,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,   850,    -1,    -1,    -1,    -1,
      -1,    -1,  1500,    -1,    -1,    -1,    -1,    -1,   863,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,  1515,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
    1647,  1648,    -1,    -1,  1651,  1652,  1743,    -1,    -1,    -1,
    1657,    -1,    -1,  1750,  1661,    -1,  1753,    -1,  1755,  1666,
      -1,  1668,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      37,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
    1787,    -1,    -1,    -1,    -1,    -1,   941,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,  1602,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,  1611,   969,    -1,    -1,    -1,    -1,    -1,
     975,    -1,  1620,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,   111,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,  1647,
      -1,    -1,    -1,  1651,  1652,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,  1782,    -1,  1665,    -1,    -1,
    1668,  1878,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,  1802,  1803,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,  1920,    -1,  1832,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,   203,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,  1743,    -1,    -1,    -1,    -1,
      -1,    -1,  1750,    -1,    -1,  1753,    -1,  1755,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,  1787,
      -1,  1908,    -1,    -1,   271,  1912,    -1,  1914,    -1,    -1,
    1917,  1918,    -1,  1920,    -1,    -1,    -1,   284,  1925,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,  1176,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,   321,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,   340,    -1,   342,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,  1233,    -1,
    1878,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,  2006,
      -1,    -1,    -1,    -1,  1249,    -1,  2013,    -1,    -1,    -1,
      -1,  2018,  2019,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,  1920,    -1,  2041,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,  2149,    -1,    -1,    -1,    -1,    -1,    -1,  2156,
    2157,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,   439,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,  2089,    -1,  2091,    -1,    -1,  2094,  2095,  2096,
     457,    -1,    -1,    -1,    -1,  2102,  2103,    -1,    -1,    -1,
      -1,    -1,    -1,   470,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,   491,    -1,   493,    -1,    -1,    -1,
      -1,    -1,    -1,   500,    -1,   502,   503,   111,    -1,    -1,
      -1,    -1,  2149,    -1,   118,    -1,    -1,    -1,    -1,    -1,
     517,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
     134,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,  2180,  2181,  2182,    -1,    -1,   545,    -1,
      -1,    -1,    -1,   550,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
    1445,   175,    -1,    -1,    -1,   572,    -1,    -1,    -1,  2216,
    2217,  2218,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,  1470,    -1,    -1,   202,    -1,
      -1,   598,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,  1500,   623,   624,    -1,   626,
      -1,  2149,    -1,    -1,    -1,    -1,   633,    -1,  2156,  2157,
    1515,    -1,    -1,    -1,    -1,    -1,    -1,   251,    -1,    -1,
     647,    -1,   649,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   271,    -1,    -1,
      -1,    -1,    -1,   670,    -1,    -1,    -1,    -1,    -1,    -1,
     284,    -1,    -1,   287,    -1,    -1,    -1,    -1,    -1,   293,
      -1,    -1,    -1,   690,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   313,
     707,    -1,    -1,   317,   711,   712,    -1,   321,    -1,    -1,
     324,   718,    -1,    -1,    -1,    -1,   723,  1602,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,  1611,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,  1620,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,   750,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,  1647,    -1,    -1,    -1,  1651,  1652,    -1,    -1,
     384,   385,    -1,    -1,    -1,    -1,   783,    -1,    -1,    -1,
    1665,    -1,    -1,  1668,    -1,    -1,    -1,   401,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,   439,   440,    -1,   442,    -1,
      -1,    -1,    -1,    -1,   448,    -1,    -1,   451,    -1,   453,
     454,    -1,    -1,    -1,    -1,    -1,    -1,   854,    -1,    -1,
     464,    -1,    -1,   467,   468,   469,   470,    -1,  1743,   473,
      -1,    -1,    -1,    -1,   871,  1750,   480,    -1,  1753,    -1,
    1755,    -1,    -1,    -1,    -1,    -1,   883,    -1,    -1,   886,
     887,   888,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,     3,    -1,   906,
      -1,    -1,  1787,    -1,    -1,    -1,   520,    13,    14,    15,
      16,    17,    -1,    -1,    20,    -1,    22,    23,    24,    25,
      26,    27,    28,    29,    30,    31,    32,    33,    34,    35,
      36,    37,    38,    39,    40,    41,    42,    43,    44,    45,
      46,    47,    48,    49,    50,    51,    52,    53,    54,    -1,
      56,    57,    -1,    59,    -1,    -1,    62,    -1,   572,   573,
      -1,   575,    -1,    -1,    -1,    -1,    -1,    -1,   975,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,   598,    -1,    -1,    -1,    -1,   603,
     997,    -1,    -1,  1878,    -1,    -1,  1003,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   621,    -1,   623,
     116,   117,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   633,
      -1,   635,    -1,    -1,    -1,    -1,     1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,  1920,    -1,   143,    -1,    -1,
      -1,    -1,    -1,    18,  1051,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,   670,   671,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,   172,   173,   682,  1076,
     684,    -1,    -1,    -1,   180,   181,   690,    -1,   692,    -1,
      55,    -1,  1089,    58,   698,    60,    61,    -1,    63,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    78,    -1,    80,    81,    -1,    83,   723,
      -1,    86,    87,    88,    89,    90,    91,    92,    -1,    94,
      95,    96,    97,    98,    99,   100,   101,   102,   103,   104,
     105,   106,    -1,   108,    -1,   110,   111,   112,    -1,   114,
     115,   116,   117,   118,   119,   120,   121,   122,   123,   124,
     125,   126,   127,   128,   129,    -1,   131,   132,   133,    -1,
     135,   136,    -1,   777,   778,    -1,    -1,    -1,   143,   783,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,  1199,    -1,   169,    -1,    -1,   172,   173,    -1,
      -1,    -1,   177,    -1,   179,   180,   181,   182,   183,   184,
     185,    -1,    -1,  1220,    -1,    -1,    -1,    -1,    -1,   194,
      -1,    55,    -1,    -1,    58,    -1,    60,    61,   842,    63,
      -1,    -1,    -1,    -1,    -1,    -1,   850,    -1,    -1,    -1,
     854,    -1,  1249,    -1,    -1,    -1,    80,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,  2149,    -1,    -1,    -1,    -1,    -1,
      -1,  2156,  2157,    -1,    -1,    -1,   110,   111,   112,    -1,
     114,   115,   116,   117,   118,   119,   120,   121,   122,   123,
     124,   125,   126,   127,   128,    -1,    -1,   131,   132,   133,
    1307,   135,   136,    -1,    -1,    -1,    -1,    -1,    -1,   143,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,   939,    -1,    -1,  1335,    -1,
      -1,    -1,    -1,    -1,    -1,   169,    -1,    -1,   172,   173,
      -1,    -1,   956,    -1,    -1,   179,   180,   181,   182,   183,
     184,   185,    -1,    -1,    -1,   969,    -1,    -1,   192,    -1,
      -1,   975,  1369,    -1,  1371,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   992,    -1,
     994,    -1,    -1,   997,    -1,   999,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,  1011,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,     1,    -1,    -1,    -1,
    1417,    -1,  1419,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    18,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,  1050,  1051,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,  1066,    -1,    -1,    -1,    -1,  1464,  1465,    -1,
      55,    -1,    -1,    58,  1471,    60,    61,    -1,    63,    -1,
      -1,    -1,  1086,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    78,    79,    80,    81,    -1,    83,    84,
      85,    86,    87,    88,    89,    90,    91,    92,    -1,    94,
      95,    96,    97,    98,    99,   100,   101,   102,   103,   104,
     105,   106,    -1,   108,    -1,   110,   111,   112,    -1,   114,
     115,   116,   117,   118,   119,   120,   121,   122,   123,   124,
     125,   126,   127,   128,   129,   130,   131,   132,   133,    -1,
     135,   136,    -1,    -1,    -1,  1552,  1553,    -1,   143,    -1,
     145,  1165,    -1,    -1,  1168,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,  1176,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,   168,   169,    -1,    -1,   172,   173,    -1,
      -1,    -1,   177,    -1,   179,   180,   181,   182,   183,   184,
     185,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   194,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,  1618,    -1,    -1,  1621,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,  1640,    -1,  1249,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,  1659,    -1,    -1,    -1,    -1,    -1,  1665,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
    1294,  1295,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,  1325,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,  1338,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,  1741,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,  1750,    -1,    -1,     1,    -1,     3,     4,
       5,     6,     7,     8,     9,    10,    11,    12,    13,    14,
      15,    16,    17,    18,    -1,    20,    -1,    22,    23,    24,
      25,    26,    27,    28,    29,    30,    31,    32,    33,    34,
      35,    36,    37,    38,    39,    40,    41,    42,    43,    44,
      45,    46,    47,    48,    49,    50,    51,    52,    53,    54,
      -1,    56,    57,    -1,    59,    -1,    -1,    62,    -1,    64,
      65,    66,    67,    68,    69,    70,    71,    72,  1825,    -1,
      -1,    76,    -1,    -1,    -1,    80,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,  1850,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,   108,    -1,    -1,  1470,  1471,   113,   114,
      -1,   116,   117,   118,   119,   120,   121,   122,   123,   124,
     125,    -1,    -1,    -1,   129,    -1,    -1,    -1,  1885,    -1,
      -1,    -1,    -1,    -1,    -1,  1499,    -1,    -1,   143,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,  1515,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,   169,   170,    -1,   172,   173,    -1,
    1534,  1535,    -1,    -1,    -1,   180,   181,     4,     5,     6,
       7,     8,     9,    10,    11,    12,    -1,   192,    -1,   194,
      -1,    18,    -1,    20,    -1,    22,    23,    24,    25,    26,
      27,    28,    29,    30,    31,    32,    33,    34,    35,    36,
      37,    38,    39,    40,    41,    42,    43,    44,    45,    46,
      47,    48,    49,    50,    51,    52,    53,    54,    -1,    56,
      57,    -1,    59,    -1,    -1,    62,    -1,    -1,    65,    66,
      67,    68,    69,    70,    71,    -1,    -1,  1611,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,  1620,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,  2038,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,  1665,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,  1691,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    18,    -1,   171,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   194,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    55,
      -1,    -1,    58,    -1,    60,    61,  1750,    63,    -1,    -1,
      -1,  1755,    -1,    -1,    -1,    -1,  1760,    -1,    -1,    -1,
      -1,    -1,    78,    -1,    80,    81,    -1,    83,    84,    85,
      86,    87,    88,    89,    90,    91,    92,    -1,    94,    95,
      96,    97,  1786,    -1,   100,   101,   102,   103,   104,   105,
     106,    -1,   108,    -1,   110,   111,   112,    -1,   114,   115,
     116,   117,   118,   119,   120,   121,   122,   123,   124,   125,
     126,   127,   128,   129,    -1,   131,   132,   133,    -1,   135,
     136,    -1,    -1,    -1,    -1,    -1,    -1,   143,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,   169,    -1,    -1,   172,   173,    -1,    -1,
      -1,   177,    -1,   179,   180,   181,   182,   183,   184,   185,
      -1,    -1,    -1,    -1,  1878,    -1,    -1,    -1,   194,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,  1906,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,  1935,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,     1,    -1,     3,     4,     5,     6,     7,     8,
       9,    10,    11,    12,    13,    14,    15,    16,    17,    18,
      -1,    20,    -1,    22,    23,    24,    25,    26,    27,    28,
      29,    30,    31,    32,    33,    34,    35,    36,    37,    38,
      39,    40,    41,    42,    43,    44,    45,    46,    47,    48,
      49,    50,    51,    52,    53,    54,    55,    56,    57,    58,
      59,    60,    61,    62,    63,    64,    65,    66,    67,    68,
      69,    70,    71,    72,    -1,    -1,    -1,    76,    -1,    78,
      79,    80,    81,  2027,    83,    -1,  2030,    86,    87,    88,
      89,    90,    91,    92,    -1,    94,    95,    96,    97,    98,
      99,   100,   101,   102,   103,   104,   105,   106,    -1,   108,
      -1,   110,   111,   112,   113,   114,   115,   116,   117,   118,
     119,   120,   121,   122,   123,   124,   125,   126,   127,   128,
     129,   130,   131,   132,   133,    -1,   135,   136,    -1,    -1,
      -1,    -1,    -1,    -1,   143,    -1,   145,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   168,
     169,    -1,    -1,   172,   173,    -1,    -1,    -1,   177,    -1,
     179,   180,   181,   182,   183,   184,   185,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,     1,   194,     3,     4,     5,     6,
       7,     8,     9,    10,    11,    12,    13,    14,    15,    16,
      17,    18,    -1,    20,    -1,    22,    23,    24,    25,    26,
      27,    28,    29,    30,    31,    32,    33,    34,    35,    36,
      37,    38,    39,    40,    41,    42,    43,    44,    45,    46,
      47,    48,    49,    50,    51,    52,    53,    54,    55,    56,
      57,    58,    59,    60,    61,    62,    63,    64,    65,    66,
      67,    68,    69,    70,    71,    72,    -1,    -1,    -1,    76,
      -1,    78,    79,    80,    81,    -1,    83,    -1,    -1,    86,
      87,    88,    89,    90,    91,    92,    -1,    94,    95,    96,
      97,    98,    99,   100,   101,   102,   103,   104,   105,   106,
      -1,   108,    -1,   110,   111,   112,   113,   114,   115,   116,
     117,   118,   119,   120,   121,   122,   123,   124,   125,   126,
     127,   128,   129,   130,   131,   132,   133,    -1,   135,   136,
      -1,    -1,    -1,    -1,    -1,    -1,   143,    -1,   145,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,   169,    -1,    -1,   172,   173,    -1,    -1,    -1,
     177,    -1,   179,   180,   181,   182,   183,   184,   185,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   194,     3,     4,
       5,     6,     7,     8,     9,    10,    11,    12,    13,    14,
      15,    16,    17,    18,    -1,    20,    -1,    22,    23,    24,
      25,    26,    27,    28,    29,    30,    31,    32,    33,    34,
      35,    36,    37,    38,    39,    40,    41,    42,    43,    44,
      45,    46,    47,    48,    49,    50,    51,    52,    -1,    -1,
      55,    -1,    57,    58,    59,    60,    61,    -1,    63,    64,
      65,    66,    67,    68,    69,    70,    71,    72,    -1,    -1,
      -1,    76,    -1,    78,    -1,    80,    81,    -1,    83,    -1,
      -1,    86,    87,    88,    89,    90,    91,    92,    -1,    94,
      95,    96,    97,    98,    99,   100,   101,   102,   103,   104,
     105,   106,    -1,   108,    -1,   110,   111,   112,   113,   114,
     115,   116,   117,   118,   119,   120,   121,   122,   123,   124,
     125,   126,   127,   128,   129,    -1,   131,   132,   133,    -1,
     135,   136,    -1,    -1,    -1,    -1,    -1,    -1,   143,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,   169,    -1,    -1,   172,   173,    -1,
      -1,    -1,   177,    -1,   179,   180,   181,   182,   183,   184,
     185,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   194,
       3,     4,     5,     6,     7,     8,     9,    10,    11,    12,
      13,    14,    15,    16,    17,    18,    -1,    20,    -1,    22,
      23,    24,    25,    26,    27,    28,    29,    30,    31,    32,
      33,    34,    35,    36,    37,    38,    39,    40,    41,    42,
      43,    44,    45,    46,    47,    48,    49,    50,    51,    52,
      -1,    -1,    55,    -1,    57,    58,    59,    60,    61,    -1,
      63,    64,    65,    66,    67,    68,    69,    70,    71,    72,
      -1,    -1,    -1,    76,    -1,    -1,    -1,    80,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   110,   111,   112,
     113,   114,   115,   116,   117,   118,   119,   120,   121,   122,
     123,   124,   125,   126,   127,   128,    -1,    -1,   131,   132,
     133,    -1,   135,   136,    -1,    -1,    -1,    -1,    -1,    -1,
     143,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,   158,   159,    -1,    -1,   162,
     163,    -1,    -1,    -1,    -1,    -1,   169,   170,   171,   172,
     173,    -1,    -1,    -1,    -1,    -1,   179,   180,   181,   182,
     183,   184,   185,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,   194,     3,     4,     5,     6,     7,     8,     9,    10,
      11,    12,    13,    14,    15,    16,    17,    18,    -1,    20,
      -1,    22,    23,    24,    25,    26,    27,    28,    29,    30,
      31,    32,    33,    34,    35,    36,    37,    38,    39,    40,
      41,    42,    43,    44,    45,    46,    47,    48,    49,    50,
      51,    52,    -1,    -1,    55,    -1,    57,    58,    59,    60,
      61,    -1,    63,    64,    65,    66,    67,    68,    69,    70,
      71,    72,    -1,    -1,    -1,    76,    -1,    -1,    -1,    80,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   110,
     111,   112,   113,   114,   115,   116,   117,   118,   119,   120,
     121,   122,   123,   124,   125,   126,   127,   128,    -1,    -1,
     131,   132,   133,    -1,   135,   136,    -1,    -1,    -1,    -1,
      -1,    -1,   143,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   158,   159,    -1,
      -1,   162,   163,    -1,    -1,    -1,    -1,    -1,   169,   170,
      -1,   172,   173,    -1,    -1,    -1,    -1,    -1,   179,   180,
     181,   182,   183,   184,   185,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,   194,     3,     4,     5,     6,     7,     8,
       9,    10,    11,    12,    13,    14,    15,    16,    17,    -1,
      -1,    20,    -1,    22,    23,    24,    25,    26,    27,    28,
      29,    30,    31,    32,    33,    34,    35,    36,    37,    38,
      39,    40,    41,    42,    43,    44,    45,    46,    47,    48,
      49,    50,    51,    52,    53,    54,    -1,    56,    57,    -1,
      59,    -1,    -1,    62,    13,    14,    15,    16,    17,    -1,
      -1,    20,    -1,    22,    23,    24,    25,    26,    27,    28,
      29,    30,    31,    32,    33,    34,    35,    36,    37,    38,
      39,    40,    41,    42,    43,    44,    45,    46,    47,    48,
      49,    50,    51,    52,    53,    54,    -1,    56,    57,    -1,
      59,    -1,    -1,    62,    -1,   114,    -1,   116,   117,   118,
     119,   120,   121,   122,   123,   124,   125,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,   143,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
     169,   170,    -1,   172,   173,    -1,    -1,    -1,   177,    -1,
      -1,   180,   181,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,   192,     3,     4,     5,     6,     7,     8,
       9,    10,    11,    12,    13,    14,    15,    16,    17,    -1,
      -1,    20,    -1,    22,    23,    24,    25,    26,    27,    28,
      29,    30,    31,    32,    33,    34,    35,    36,    37,    38,
      39,    40,    41,    42,    43,    44,    45,    46,    47,    48,
      49,    50,    51,    52,    53,    54,    -1,    56,    57,    -1,
      59,    -1,    -1,    62,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,   114,    -1,   116,   117,   118,
     119,   120,   121,   122,   123,   124,   125,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,   143,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
     169,   170,    -1,   172,   173,    -1,    -1,    -1,    -1,    -1,
      -1,   180,   181,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,   192,     4,     5,     6,     7,     8,     9,
      10,    11,    12,    13,    14,    15,    16,    17,    18,    -1,
      20,    -1,    22,    23,    24,    25,    26,    27,    28,    29,
      30,    31,    32,    33,    34,    35,    36,    37,    38,    39,
      40,    41,    42,    43,    44,    45,    46,    47,    48,    49,
      50,    51,    52,    -1,    -1,    -1,    -1,    57,    -1,    59,
      -1,    -1,    -1,    -1,    64,    65,    66,    67,    68,    69,
      70,    71,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    79,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,   114,    -1,   116,   117,   118,   119,
     120,   121,   122,   123,   124,   125,    -1,    -1,    -1,    -1,
     130,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,   143,    -1,   145,   146,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   169,
     170,   171,   172,   173,    -1,    -1,    -1,    -1,    -1,    -1,
     180,   181,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,   192,     4,     5,     6,     7,     8,     9,    10,
      11,    12,    13,    14,    15,    16,    17,    -1,    -1,    20,
      -1,    22,    23,    24,    25,    26,    27,    28,    29,    30,
      31,    32,    33,    34,    35,    36,    37,    38,    39,    40,
      41,    42,    43,    44,    45,    46,    47,    48,    49,    50,
      51,    52,    53,    54,    -1,    56,    57,    -1,    59,    -1,
      -1,    62,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,   114,    -1,   116,   117,   118,   119,   120,
     121,   122,   123,   124,   125,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,   143,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   169,   170,
      -1,   172,   173,    -1,    -1,    -1,   177,    -1,    -1,   180,
     181,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,   192,     4,     5,     6,     7,     8,     9,    10,    11,
      12,    13,    14,    15,    16,    17,    -1,    -1,    20,    -1,
      22,    23,    24,    25,    26,    27,    28,    29,    30,    31,
      32,    33,    34,    35,    36,    37,    38,    39,    40,    41,
      42,    43,    44,    45,    46,    47,    48,    49,    50,    51,
      52,    53,    54,    -1,    56,    57,    -1,    59,    -1,    -1,
      62,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,   114,    -1,   116,   117,   118,   119,   120,   121,
     122,   123,   124,   125,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,   143,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   169,   170,    -1,
     172,   173,    -1,    -1,    -1,    -1,    -1,    -1,   180,   181,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
     192,     3,     4,     5,     6,     7,     8,     9,    10,    11,
      12,    13,    14,    15,    16,    17,    18,    -1,    20,    -1,
      22,    23,    24,    25,    26,    27,    28,    29,    30,    31,
      32,    33,    34,    35,    36,    37,    38,    39,    40,    41,
      42,    43,    44,    45,    46,    47,    48,    49,    50,    51,
      52,    -1,    -1,    55,    -1,    57,    58,    59,    60,    61,
      -1,    63,    64,    65,    66,    67,    68,    69,    70,    71,
      72,    -1,    -1,    -1,    76,    -1,    -1,    -1,    80,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   110,   111,
     112,   113,   114,   115,   116,   117,   118,   119,   120,   121,
     122,   123,   124,   125,   126,   127,   128,    -1,    -1,   131,
     132,   133,    -1,   135,   136,    -1,    -1,    -1,    -1,    -1,
      -1,   143,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   169,    -1,   171,
     172,   173,    -1,    -1,    -1,    -1,    -1,   179,   180,   181,
     182,   183,   184,   185,     3,     4,     5,     6,     7,     8,
       9,    10,    11,    12,    13,    14,    15,    16,    17,    18,
      -1,    20,    -1,    22,    23,    24,    25,    26,    27,    28,
      29,    30,    31,    32,    33,    34,    35,    36,    37,    38,
      39,    40,    41,    42,    43,    44,    45,    46,    47,    48,
      49,    50,    51,    52,    -1,    -1,    55,    -1,    57,    58,
      59,    60,    61,    -1,    63,    64,    65,    66,    67,    68,
      69,    70,    71,    72,    -1,    -1,    -1,    76,    -1,    -1,
      -1,    80,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,   110,   111,   112,   113,   114,   115,   116,   117,   118,
     119,   120,   121,   122,   123,   124,   125,   126,   127,   128,
      -1,    -1,   131,   132,   133,    -1,   135,   136,    -1,    -1,
      -1,    -1,    -1,    -1,   143,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
     169,    -1,    -1,   172,   173,    -1,    -1,    -1,    -1,    -1,
     179,   180,   181,   182,   183,   184,   185,     4,     5,     6,
       7,     8,     9,    10,    11,    12,    13,    14,    15,    16,
      17,    18,    -1,    20,    -1,    22,    23,    24,    25,    26,
      27,    28,    29,    30,    31,    32,    33,    34,    35,    36,
      37,    38,    39,    40,    41,    42,    43,    44,    45,    46,
      47,    48,    49,    50,    51,    52,    -1,    -1,    55,    -1,
      57,    58,    59,    60,    61,    -1,    63,    64,    65,    66,
      67,    68,    69,    70,    71,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    80,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,   110,   111,   112,    -1,   114,   115,   116,
     117,   118,   119,   120,   121,   122,   123,   124,   125,   126,
     127,   128,    -1,    -1,   131,   132,   133,    -1,   135,   136,
      -1,    -1,    -1,    -1,    -1,    -1,   143,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,   169,   170,    -1,   172,   173,   174,   175,    -1,
      -1,    -1,   179,   180,   181,   182,   183,   184,   185,     4,
       5,     6,     7,     8,     9,    10,    11,    12,    13,    14,
      15,    16,    17,    18,    -1,    20,    -1,    22,    23,    24,
      25,    26,    27,    28,    29,    30,    31,    32,    33,    34,
      35,    36,    37,    38,    39,    40,    41,    42,    43,    44,
      45,    46,    47,    48,    49,    50,    51,    52,    -1,    -1,
      55,    -1,    57,    58,    59,    60,    61,    -1,    63,    64,
      65,    66,    67,    68,    69,    70,    71,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    80,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,   110,   111,   112,    -1,   114,
     115,   116,   117,   118,   119,   120,   121,   122,   123,   124,
     125,   126,   127,   128,    -1,    -1,   131,   132,   133,    -1,
     135,   136,    -1,    -1,    -1,    -1,    -1,    -1,   143,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,   169,   170,    -1,   172,   173,   174,
     175,    -1,    -1,    -1,   179,   180,   181,   182,   183,   184,
     185,     4,     5,     6,     7,     8,     9,    10,    11,    12,
      13,    14,    15,    16,    17,    18,    -1,    20,    -1,    22,
      23,    24,    25,    26,    27,    28,    29,    30,    31,    32,
      33,    34,    35,    36,    37,    38,    39,    40,    41,    42,
      43,    44,    45,    46,    47,    48,    49,    50,    51,    52,
      -1,    -1,    55,    -1,    57,    58,    59,    60,    61,    -1,
      63,    64,    65,    66,    67,    68,    69,    70,    71,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    80,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   110,   111,   112,
      -1,   114,   115,   116,   117,   118,   119,   120,   121,   122,
     123,   124,   125,   126,   127,   128,    -1,    -1,   131,   132,
     133,    -1,   135,   136,    -1,    -1,    -1,    -1,    -1,    -1,
     143,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,   169,   170,    -1,   172,
     173,   174,   175,    -1,    -1,    -1,   179,   180,   181,   182,
     183,   184,   185,     4,     5,     6,     7,     8,     9,    10,
      11,    12,    13,    14,    15,    16,    17,    18,    -1,    20,
      -1,    22,    23,    24,    25,    26,    27,    28,    29,    30,
      31,    32,    33,    34,    35,    36,    37,    38,    39,    40,
      41,    42,    43,    44,    45,    46,    47,    48,    49,    50,
      51,    52,    -1,    -1,    55,    -1,    57,    58,    59,    60,
      61,    -1,    63,    64,    65,    66,    67,    68,    69,    70,
      71,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    80,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   110,
     111,   112,    -1,   114,   115,   116,   117,   118,   119,   120,
     121,   122,   123,   124,   125,   126,   127,   128,    -1,    -1,
     131,   132,   133,    -1,   135,   136,    -1,    -1,    -1,    -1,
      -1,    -1,   143,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   169,   170,
      -1,   172,   173,   174,   175,    -1,    -1,    -1,   179,   180,
     181,   182,   183,   184,   185,     4,     5,     6,     7,     8,
       9,    10,    11,    12,    13,    14,    15,    16,    17,    18,
      -1,    20,    -1,    22,    23,    24,    25,    26,    27,    28,
      29,    30,    31,    32,    33,    34,    35,    36,    37,    38,
      39,    40,    41,    42,    43,    44,    45,    46,    47,    48,
      49,    50,    51,    52,    -1,    -1,    55,    -1,    57,    58,
      59,    60,    61,    -1,    63,    64,    65,    66,    67,    68,
      69,    70,    71,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    80,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,   110,   111,   112,    -1,   114,   115,   116,   117,   118,
     119,   120,   121,   122,   123,   124,   125,   126,   127,   128,
      -1,    -1,   131,   132,   133,    -1,   135,   136,    -1,    -1,
      -1,    -1,    -1,    -1,   143,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
     169,   170,    -1,   172,   173,   174,   175,    -1,    -1,    -1,
     179,   180,   181,   182,   183,   184,   185,     4,     5,     6,
       7,     8,     9,    10,    11,    12,    13,    14,    15,    16,
      17,    18,    -1,    20,    -1,    22,    23,    24,    25,    26,
      27,    28,    29,    30,    31,    32,    33,    34,    35,    36,
      37,    38,    39,    40,    41,    42,    43,    44,    45,    46,
      47,    48,    49,    50,    51,    52,    -1,    -1,    55,    -1,
      57,    58,    59,    60,    61,    -1,    63,    64,    65,    66,
      67,    68,    69,    70,    71,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    80,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,   110,   111,   112,    -1,   114,   115,   116,
     117,   118,   119,   120,   121,   122,   123,   124,   125,   126,
     127,   128,    -1,    -1,   131,   132,   133,    -1,   135,   136,
      -1,    -1,    -1,    -1,    -1,    -1,   143,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,   169,   170,    -1,   172,   173,   174,   175,    -1,
      -1,    -1,   179,   180,   181,   182,   183,   184,   185,     4,
       5,     6,     7,     8,     9,    10,    11,    12,    13,    14,
      15,    16,    17,    18,    -1,    20,    -1,    22,    23,    24,
      25,    26,    27,    28,    29,    30,    31,    32,    33,    34,
      35,    36,    37,    38,    39,    40,    41,    42,    43,    44,
      45,    46,    47,    48,    49,    50,    51,    52,    -1,    -1,
      55,    -1,    57,    58,    59,    60,    61,    -1,    63,    64,
      65,    66,    67,    68,    69,    70,    71,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    80,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,   110,   111,   112,    -1,   114,
     115,   116,   117,   118,   119,   120,   121,   122,   123,   124,
     125,   126,   127,   128,    -1,    -1,   131,   132,   133,    -1,
     135,   136,    -1,    -1,    -1,    -1,    -1,    -1,   143,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,   169,    -1,    -1,   172,   173,   174,
      -1,    -1,    -1,    -1,   179,   180,   181,   182,   183,   184,
     185,     4,     5,     6,     7,     8,     9,    10,    11,    12,
      13,    14,    15,    16,    17,    18,    -1,    20,    -1,    22,
      23,    24,    25,    26,    27,    28,    29,    30,    31,    32,
      33,    34,    35,    36,    37,    38,    39,    40,    41,    42,
      43,    44,    45,    46,    47,    48,    49,    50,    51,    52,
      -1,    -1,    55,    -1,    57,    58,    59,    60,    61,    -1,
      63,    64,    65,    66,    67,    68,    69,    70,    71,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    80,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   110,   111,   112,
      -1,   114,   115,   116,   117,   118,   119,   120,   121,   122,
     123,   124,   125,   126,   127,   128,    -1,    -1,   131,   132,
     133,    -1,   135,   136,    -1,    -1,    -1,    -1,    -1,    -1,
     143,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,   169,    -1,    -1,   172,
     173,   174,    -1,    -1,    -1,    -1,   179,   180,   181,   182,
     183,   184,   185,     4,     5,     6,     7,     8,     9,    10,
      11,    12,    13,    14,    15,    16,    17,    18,    -1,    20,
      -1,    22,    23,    24,    25,    26,    27,    28,    29,    30,
      31,    32,    33,    34,    35,    36,    37,    38,    39,    40,
      41,    42,    43,    44,    45,    46,    47,    48,    49,    50,
      51,    52,    -1,    -1,    55,    -1,    57,    58,    59,    60,
      61,    -1,    63,    64,    65,    66,    67,    68,    69,    70,
      71,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    80,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   110,
     111,   112,    -1,   114,   115,   116,   117,   118,   119,   120,
     121,   122,   123,   124,   125,   126,   127,   128,    -1,    -1,
     131,   132,   133,    -1,   135,   136,    -1,    -1,    -1,    -1,
      -1,    -1,   143,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   169,    -1,
      -1,   172,   173,   174,    -1,    -1,    -1,    -1,   179,   180,
     181,   182,   183,   184,   185,     4,     5,     6,     7,     8,
       9,    10,    11,    12,    13,    14,    15,    16,    17,    18,
      -1,    20,    -1,    22,    23,    24,    25,    26,    27,    28,
      29,    30,    31,    32,    33,    34,    35,    36,    37,    38,
      39,    40,    41,    42,    43,    44,    45,    46,    47,    48,
      49,    50,    51,    52,    -1,    -1,    55,    -1,    57,    58,
      59,    60,    61,    -1,    63,    64,    65,    66,    67,    68,
      69,    70,    71,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    80,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,   110,   111,   112,    -1,   114,   115,   116,   117,   118,
     119,   120,   121,   122,   123,   124,   125,   126,   127,   128,
      -1,    -1,   131,   132,   133,    -1,   135,   136,    -1,    -1,
      -1,    -1,    -1,    -1,   143,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
     169,    -1,    -1,   172,   173,   174,    -1,    -1,    -1,    -1,
     179,   180,   181,   182,   183,   184,   185,     4,     5,     6,
       7,     8,     9,    10,    11,    12,    13,    14,    15,    16,
      17,    18,    -1,    20,    -1,    22,    23,    24,    25,    26,
      27,    28,    29,    30,    31,    32,    33,    34,    35,    36,
      37,    38,    39,    40,    41,    42,    43,    44,    45,    46,
      47,    48,    49,    50,    51,    52,    -1,    -1,    55,    -1,
      57,    58,    59,    60,    61,    -1,    63,    64,    65,    66,
      67,    68,    69,    70,    71,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    80,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,   110,   111,   112,    -1,   114,   115,   116,
     117,   118,   119,   120,   121,   122,   123,   124,   125,   126,
     127,   128,    -1,    -1,   131,   132,   133,    -1,   135,   136,
      -1,    -1,    -1,    -1,    -1,    -1,   143,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,   169,    -1,    -1,   172,   173,   174,    -1,    -1,
      -1,    -1,   179,   180,   181,   182,   183,   184,   185,     4,
       5,     6,     7,     8,     9,    10,    11,    12,    13,    14,
      15,    16,    17,    18,    -1,    20,    -1,    22,    23,    24,
      25,    26,    27,    28,    29,    30,    31,    32,    33,    34,
      35,    36,    37,    38,    39,    40,    41,    42,    43,    44,
      45,    46,    47,    48,    49,    50,    51,    52,    -1,    -1,
      55,    -1,    57,    58,    59,    60,    61,    -1,    63,    64,
      65,    66,    67,    68,    69,    70,    71,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    80,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,   110,   111,   112,    -1,   114,
     115,   116,   117,   118,   119,   120,   121,   122,   123,   124,
     125,   126,   127,   128,    -1,    -1,   131,   132,   133,    -1,
     135,   136,    -1,    -1,    -1,    -1,    -1,    -1,   143,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,   169,    -1,    -1,   172,   173,   174,
      -1,    -1,    -1,    -1,   179,   180,   181,   182,   183,   184,
     185,     4,     5,     6,     7,     8,     9,    10,    11,    12,
      13,    14,    15,    16,    17,    18,    -1,    20,    -1,    22,
      23,    24,    25,    26,    27,    28,    29,    30,    31,    32,
      33,    34,    35,    36,    37,    38,    39,    40,    41,    42,
      43,    44,    45,    46,    47,    48,    49,    50,    51,    52,
      -1,    -1,    55,    -1,    57,    58,    59,    60,    61,    -1,
      63,    64,    65,    66,    67,    68,    69,    70,    71,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    80,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   110,   111,   112,
      -1,   114,   115,   116,   117,   118,   119,   120,   121,   122,
     123,   124,   125,   126,   127,   128,    -1,    -1,   131,   132,
     133,    -1,   135,   136,    -1,    -1,    -1,    -1,    -1,    -1,
     143,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,   169,    -1,    -1,   172,
     173,    -1,    -1,    -1,    -1,    -1,   179,   180,   181,   182,
     183,   184,   185,     4,     5,     6,     7,     8,     9,    10,
      11,    12,    13,    14,    15,    16,    17,    18,    -1,    20,
      -1,    22,    23,    24,    25,    26,    27,    28,    29,    30,
      31,    32,    33,    34,    35,    36,    37,    38,    39,    40,
      41,    42,    43,    44,    45,    46,    47,    48,    49,    50,
      51,    52,    -1,    -1,    55,    -1,    57,    58,    59,    60,
      61,    -1,    63,    64,    65,    66,    67,    68,    69,    70,
      71,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    80,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   110,
     111,   112,    -1,   114,   115,   116,   117,   118,   119,   120,
     121,   122,   123,   124,   125,   126,   127,   128,    -1,    -1,
     131,   132,   133,    -1,   135,   136,    -1,    -1,    -1,    -1,
      -1,    -1,   143,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   169,    -1,
      -1,   172,   173,    -1,    -1,    -1,    -1,    -1,   179,   180,
     181,   182,   183,   184,   185,     4,     5,     6,     7,     8,
       9,    10,    11,    12,    13,    14,    15,    16,    17,    18,
      -1,    20,    -1,    22,    23,    24,    25,    26,    27,    28,
      29,    30,    31,    32,    33,    34,    35,    36,    37,    38,
      39,    40,    41,    42,    43,    44,    45,    46,    47,    48,
      49,    50,    51,    52,    -1,    -1,    55,    -1,    57,    58,
      59,    60,    61,    -1,    63,    64,    65,    66,    67,    68,
      69,    70,    71,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    80,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,   110,   111,   112,    -1,   114,   115,   116,   117,   118,
     119,   120,   121,   122,   123,   124,   125,   126,   127,   128,
      -1,    -1,   131,   132,   133,    -1,   135,   136,    -1,    -1,
      -1,    -1,    -1,    -1,   143,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
     169,    -1,    -1,   172,   173,    -1,    -1,    -1,    -1,    -1,
     179,   180,   181,   182,   183,   184,   185,     4,     5,     6,
       7,     8,     9,    10,    11,    12,    13,    14,    15,    16,
      17,    18,    -1,    20,    -1,    22,    23,    24,    25,    26,
      27,    28,    29,    30,    31,    32,    33,    34,    35,    36,
      37,    38,    39,    40,    41,    42,    43,    44,    45,    46,
      47,    48,    49,    50,    51,    52,    -1,    -1,    55,    -1,
      57,    58,    59,    60,    61,    -1,    63,    64,    65,    66,
      67,    68,    69,    70,    71,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    80,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,   110,   111,   112,    -1,   114,   115,   116,
     117,   118,   119,   120,   121,   122,   123,   124,   125,   126,
     127,   128,    -1,    -1,   131,   132,   133,    -1,   135,   136,
      -1,    -1,    -1,    -1,    -1,    -1,   143,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,   169,    -1,    -1,   172,   173,    -1,    -1,    -1,
      -1,    -1,   179,   180,   181,   182,   183,   184,   185,     1,
      -1,     3,     4,     5,     6,     7,     8,     9,    10,    11,
      12,    13,    14,    15,    16,    17,    18,    -1,    20,    -1,
      22,    23,    24,    25,    26,    27,    28,    29,    30,    31,
      32,    33,    34,    35,    36,    37,    38,    39,    40,    41,
      42,    43,    44,    45,    46,    47,    48,    49,    50,    51,
      52,    53,    54,    -1,    56,    57,    -1,    59,    -1,    -1,
      62,    -1,    64,    65,    66,    67,    68,    69,    70,    71,
      72,    -1,    -1,    -1,    76,    -1,    -1,    79,    -1,    -1,
      -1,    -1,    84,    85,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,   113,    -1,    -1,   116,   117,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   130,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,   143,    -1,   145,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,   168,    -1,    -1,    -1,
     172,   173,    -1,    -1,    -1,    -1,    -1,    -1,   180,   181,
       1,    -1,     3,     4,     5,     6,     7,     8,     9,    10,
      11,    12,    13,    14,    15,    16,    17,    18,    -1,    20,
      -1,    22,    23,    24,    25,    26,    27,    28,    29,    30,
      31,    32,    33,    34,    35,    36,    37,    38,    39,    40,
      41,    42,    43,    44,    45,    46,    47,    48,    49,    50,
      51,    52,    53,    54,    -1,    56,    57,    -1,    59,    -1,
      -1,    62,    -1,    64,    65,    66,    67,    68,    69,    70,
      71,    72,    -1,    -1,    -1,    76,    -1,    -1,    79,    -1,
      -1,    -1,    -1,    84,    85,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,   113,    -1,    -1,   116,   117,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   130,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,   143,    -1,   145,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   168,    -1,     1,
      -1,   172,   173,    -1,    -1,    -1,    -1,    -1,    -1,   180,
     181,    13,    14,    15,    16,    17,    18,    -1,    20,    -1,
      22,    23,    24,    25,    26,    27,    28,    29,    30,    31,
      32,    33,    34,    35,    36,    37,    38,    39,    40,    41,
      42,    43,    44,    45,    46,    47,    48,    49,    50,    51,
      52,    53,    54,    -1,    56,    57,    -1,    59,    -1,    -1,
      62,    -1,    64,    65,    66,    67,    68,    69,    70,    71,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,   116,   117,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,   143,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,   168,    -1,     1,    -1,
     172,   173,    -1,    -1,    -1,    -1,    -1,    -1,   180,   181,
      13,    14,    15,    16,    17,    18,    -1,    20,    -1,    22,
      23,    24,    25,    26,    27,    28,    29,    30,    31,    32,
      33,    34,    35,    36,    37,    38,    39,    40,    41,    42,
      43,    44,    45,    46,    47,    48,    49,    50,    51,    52,
      53,    54,    -1,    56,    57,    -1,    59,    -1,    -1,    62,
      -1,    64,    65,    66,    67,    68,    69,    70,    71,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,   116,   117,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
     143,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,   168,    -1,     1,    -1,   172,
     173,    -1,    -1,    -1,    -1,    -1,    -1,   180,   181,    13,
      14,    15,    16,    17,    18,    -1,    20,    -1,    22,    23,
      24,    25,    26,    27,    28,    29,    30,    31,    32,    33,
      34,    35,    36,    37,    38,    39,    40,    41,    42,    43,
      44,    45,    46,    47,    48,    49,    50,    51,    52,    53,
      54,    -1,    56,    57,    -1,    59,    -1,    -1,    62,    -1,
      64,    65,    66,    67,    68,    69,    70,    71,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,   116,   117,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   143,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,   168,    -1,     1,    -1,   172,   173,
      -1,    -1,    -1,    -1,    -1,    -1,   180,   181,    13,    14,
      15,    16,    17,    18,    -1,    20,    -1,    22,    23,    24,
      25,    26,    27,    28,    29,    30,    31,    32,    33,    34,
      35,    36,    37,    38,    39,    40,    41,    42,    43,    44,
      45,    46,    47,    48,    49,    50,    51,    52,    53,    54,
      -1,    56,    57,    -1,    59,    -1,    -1,    62,    -1,    64,
      65,    66,    67,    68,    69,    70,    71,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,   116,   117,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   143,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,   168,    -1,     1,    -1,   172,   173,    -1,
      -1,    -1,    -1,    -1,    -1,   180,   181,    13,    14,    15,
      16,    17,    18,    -1,    20,    -1,    22,    23,    24,    25,
      26,    27,    28,    29,    30,    31,    32,    33,    34,    35,
      36,    37,    38,    39,    40,    41,    42,    43,    44,    45,
      46,    47,    48,    49,    50,    51,    52,    53,    54,    -1,
      56,    57,    -1,    59,    -1,    -1,    62,    -1,    64,    65,
      66,    67,    68,    69,    70,    71,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
     116,   117,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   143,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,   168,    -1,     1,    -1,   172,   173,    -1,    -1,
      -1,    -1,    -1,    -1,   180,   181,    13,    14,    15,    16,
      17,    18,    -1,    20,    -1,    22,    23,    24,    25,    26,
      27,    28,    29,    30,    31,    32,    33,    34,    35,    36,
      37,    38,    39,    40,    41,    42,    43,    44,    45,    46,
      47,    48,    49,    50,    51,    52,    53,    54,    -1,    56,
      57,    -1,    59,    -1,    -1,    62,    -1,    64,    65,    66,
      67,    68,    69,    70,    71,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   116,
     117,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,   143,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,   172,   173,    -1,    -1,    -1,
      -1,    -1,    -1,   180,   181,    13,    14,    15,    16,    17,
      18,    -1,    20,    -1,    22,    23,    24,    25,    26,    27,
      28,    29,    30,    31,    32,    33,    34,    35,    36,    37,
      38,    39,    40,    41,    42,    43,    44,    45,    46,    47,
      48,    49,    50,    51,    52,    -1,    -1,    -1,    -1,    57,
      -1,    59,    -1,    -1,    -1,    -1,    64,    65,    66,    67,
      68,    69,    70,    71,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    79,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,   114,    -1,   116,   117,
     118,   119,   120,   121,   122,   123,   124,   125,    -1,    -1,
      -1,    -1,   130,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,   143,    -1,   145,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,   169,   170,    -1,   172,   173,    -1,    -1,    -1,    -1,
      -1,    -1,   180,   181,    -1,    -1,    13,    14,    15,    16,
      17,    18,    -1,    20,   192,    22,    23,    24,    25,    26,
      27,    28,    29,    30,    31,    32,    33,    34,    35,    36,
      37,    38,    39,    40,    41,    42,    43,    44,    45,    46,
      47,    48,    49,    50,    51,    52,    -1,    -1,    -1,    -1,
      57,    -1,    59,    -1,    -1,    -1,    -1,    64,    65,    66,
      67,    68,    69,    70,    71,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    79,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   114,    -1,   116,
     117,   118,   119,   120,   121,   122,   123,   124,   125,    -1,
      -1,    -1,    -1,   130,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,   143,    -1,   145,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,   169,   170,    -1,   172,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,   180,   181,    -1,    -1,    13,    14,    15,
      16,    17,    18,    -1,    20,   192,    22,    23,    24,    25,
      26,    27,    28,    29,    30,    31,    32,    33,    34,    35,
      36,    37,    38,    39,    40,    41,    42,    43,    44,    45,
      46,    47,    48,    49,    50,    51,    52,    -1,    -1,    -1,
      -1,    57,    -1,    59,    -1,    -1,    -1,    -1,    64,    65,
      66,    67,    68,    69,    70,    71,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   114,    -1,
     116,   117,   118,   119,   120,   121,   122,   123,   124,   125,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   143,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,   169,   170,    -1,   172,   173,    -1,    -1,
      -1,   177,    -1,    -1,   180,   181,    -1,    -1,    13,    14,
      15,    16,    17,    18,    -1,    20,   192,    22,    23,    24,
      25,    26,    27,    28,    29,    30,    31,    32,    33,    34,
      35,    36,    37,    38,    39,    40,    41,    42,    43,    44,
      45,    46,    47,    48,    49,    50,    51,    52,    -1,    -1,
      -1,    -1,    57,    -1,    59,    -1,    -1,    -1,    -1,    64,
      65,    66,    67,    68,    69,    70,    71,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   114,
      -1,   116,   117,   118,   119,   120,   121,   122,   123,   124,
     125,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   143,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,   169,   170,    -1,   172,   173,    -1,
      -1,    -1,    -1,    -1,    -1,   180,   181,    -1,    -1,    13,
      14,    15,    16,    17,    -1,    -1,    20,   192,    22,    23,
      24,    25,    26,    27,    28,    29,    30,    31,    32,    33,
      34,    35,    36,    37,    38,    39,    40,    41,    42,    43,
      44,    45,    46,    47,    48,    49,    50,    51,    52,    53,
      54,    -1,    56,    57,    -1,    59,    -1,    -1,    62,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
     114,    -1,   116,   117,   118,   119,   120,   121,   122,   123,
     124,   125,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   143,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,   169,   170,    -1,   172,   173,
      -1,    -1,    -1,    -1,    -1,    -1,   180,   181,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   192,     3,
       4,     5,     6,     7,     8,     9,    10,    11,    12,    13,
      14,    15,    16,    17,    18,    -1,    20,    -1,    22,    23,
      24,    25,    26,    27,    28,    29,    30,    31,    32,    33,
      34,    35,    36,    37,    38,    39,    40,    41,    42,    43,
      44,    45,    46,    47,    48,    49,    50,    51,    52,    -1,
      -1,    -1,    -1,    57,    -1,    59,    -1,    -1,    -1,    -1,
      64,    65,    66,    67,    68,    69,    70,    71,    72,    -1,
      -1,    -1,    76,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      84,    85,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   113,
      -1,    -1,   116,   117,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   143,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,   168,    -1,    -1,    -1,   172,   173,
      -1,    -1,    -1,    -1,    -1,    -1,   180,   181,     3,     4,
       5,     6,     7,     8,     9,    10,    11,    12,    13,    14,
      15,    16,    17,    18,    -1,    20,    -1,    22,    23,    24,
      25,    26,    27,    28,    29,    30,    31,    32,    33,    34,
      35,    36,    37,    38,    39,    40,    41,    42,    43,    44,
      45,    46,    47,    48,    49,    50,    51,    52,    -1,    -1,
      -1,    -1,    57,    -1,    59,    -1,    -1,    -1,    -1,    64,
      65,    66,    67,    68,    69,    70,    71,    72,    -1,    -1,
      -1,    76,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   113,    -1,
      -1,   116,   117,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   143,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   172,   173,    -1,
       3,    -1,     5,    -1,    -1,   180,   181,    10,    -1,    -1,
      13,    14,    15,    16,    17,    18,    -1,    20,    -1,    22,
      23,    24,    25,    26,    27,    28,    29,    30,    31,    32,
      33,    34,    35,    36,    37,    38,    39,    40,    41,    42,
      43,    44,    45,    46,    47,    48,    49,    50,    51,    52,
      -1,    -1,    -1,    -1,    57,    -1,    59,    -1,    -1,    -1,
      -1,    64,    65,    66,    67,    68,    69,    70,    71,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    80,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
     113,    -1,    -1,   116,   117,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
     143,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   172,
     173,    -1,    -1,    -1,    -1,    -1,    -1,   180,   181,     3,
       4,     5,     6,     7,     8,     9,    10,    11,    12,    13,
      14,    15,    16,    17,    -1,    -1,    20,    -1,    22,    23,
      24,    25,    26,    27,    28,    29,    30,    31,    32,    33,
      34,    35,    36,    37,    38,    39,    40,    41,    42,    43,
      44,    45,    46,    47,    48,    49,    50,    51,    52,    53,
      54,    -1,    56,    57,    -1,    59,    -1,    -1,    62,    -1,
      -1,     4,     5,     6,     7,     8,     9,    10,    11,    12,
      13,    14,    15,    16,    17,    18,    -1,    20,    -1,    22,
      23,    24,    25,    26,    27,    28,    29,    30,    31,    32,
      33,    34,    35,    36,    37,    38,    39,    40,    41,    42,
      43,    44,    45,    46,    47,    48,    49,    50,    51,    52,
      -1,    -1,   116,   117,    57,    -1,    59,    -1,    -1,    -1,
      -1,    64,    65,    66,    67,    68,    69,    70,    71,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    79,    -1,    -1,   143,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   172,   173,
      -1,    -1,    -1,   116,   117,    -1,   180,   181,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   130,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
     143,    -1,   145,   146,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,   169,    -1,   171,   172,
     173,    -1,    -1,    -1,    -1,    -1,    -1,   180,   181,     4,
       5,     6,     7,     8,     9,    10,    11,    12,    13,    14,
      15,    16,    17,    18,    -1,    20,    -1,    22,    23,    24,
      25,    26,    27,    28,    29,    30,    31,    32,    33,    34,
      35,    36,    37,    38,    39,    40,    41,    42,    43,    44,
      45,    46,    47,    48,    49,    50,    51,    52,    -1,    -1,
      -1,    -1,    57,    -1,    59,    -1,    -1,    -1,    -1,    64,
      65,    66,    67,    68,    69,    70,    71,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    79,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,   116,   117,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,   130,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   143,    -1,
     145,   146,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,   169,    -1,   171,   172,   173,    -1,
      -1,    -1,    -1,    -1,    -1,   180,   181,     4,     5,     6,
       7,     8,     9,    10,    11,    12,    13,    14,    15,    16,
      17,    18,    -1,    20,    -1,    22,    23,    24,    25,    26,
      27,    28,    29,    30,    31,    32,    33,    34,    35,    36,
      37,    38,    39,    40,    41,    42,    43,    44,    45,    46,
      47,    48,    49,    50,    51,    52,    -1,    -1,    -1,    -1,
      57,    -1,    59,    -1,    -1,    -1,    -1,    64,    65,    66,
      67,    68,    69,    70,    71,    -1,    -1,    13,    14,    15,
      16,    17,    18,    -1,    20,    -1,    22,    23,    24,    25,
      26,    27,    28,    29,    30,    31,    32,    33,    34,    35,
      36,    37,    38,    39,    40,    41,    42,    43,    44,    45,
      46,    47,    48,    49,    50,    51,    52,    -1,    -1,   116,
     117,    57,    -1,    59,    -1,    -1,    -1,    -1,    64,    65,
      66,    67,    68,    69,    70,    71,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,   143,    -1,    -1,   146,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,   171,   172,   173,    -1,    -1,    -1,
     116,   117,    -1,   180,   181,     4,     5,     6,     7,     8,
       9,    10,    11,    12,    13,    14,    15,    16,    17,    18,
      -1,    20,    -1,    22,    23,    24,    25,    26,    27,    28,
      29,    30,    31,    32,    33,    34,    35,    36,    37,    38,
      39,    40,    41,    42,    43,    44,    45,    46,    47,    48,
      49,    50,    51,    52,    -1,    -1,   172,    -1,    57,    -1,
      59,    -1,    -1,    -1,    -1,    64,    65,    66,    67,    68,
      69,    70,    71,    -1,    -1,    13,    14,    15,    16,    17,
      18,    -1,    20,    -1,    22,    23,    24,    25,    26,    27,
      28,    29,    30,    31,    32,    33,    34,    35,    36,    37,
      38,    39,    40,    41,    42,    43,    44,    45,    46,    47,
      48,    49,    50,    51,    52,    -1,    -1,   116,   117,    57,
      -1,    59,    -1,    -1,    -1,    -1,    64,    65,    66,    67,
      68,    69,    70,    71,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,   143,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,   171,   172,   173,    -1,    -1,    -1,   116,   117,
      -1,   180,   181,     4,     5,     6,     7,     8,     9,    10,
      11,    12,    13,    14,    15,    16,    17,    18,    -1,    20,
      -1,    22,    23,    24,    25,    26,    27,    28,    29,    30,
      31,    32,    33,    34,    35,    36,    37,    38,    39,    40,
      41,    42,    43,    44,    45,    46,    47,    48,    49,    50,
      51,    52,    -1,    -1,   172,    -1,    57,    -1,    59,    -1,
      -1,    -1,    -1,    64,    65,    66,    67,    68,    69,    70,
      71,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,   116,   117,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,   143,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,   172,   173,   174,    -1,    -1,    -1,    -1,    -1,   180,
     181,     4,     5,     6,     7,     8,     9,    10,    11,    12,
      13,    14,    15,    16,    17,    18,    -1,    20,    -1,    22,
      23,    24,    25,    26,    27,    28,    29,    30,    31,    32,
      33,    34,    35,    36,    37,    38,    39,    40,    41,    42,
      43,    44,    45,    46,    47,    48,    49,    50,    51,    52,
      -1,    -1,    -1,    -1,    57,    -1,    59,    -1,    -1,    -1,
      -1,    64,    65,    66,    67,    68,    69,    70,    71,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,   116,   117,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
     143,    -1,    -1,   146,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   172,
     173,    -1,    -1,    -1,    -1,    -1,    -1,   180,   181,     4,
       5,     6,     7,     8,     9,    10,    11,    12,    13,    14,
      15,    16,    17,    18,    -1,    20,    -1,    22,    23,    24,
      25,    26,    27,    28,    29,    30,    31,    32,    33,    34,
      35,    36,    37,    38,    39,    40,    41,    42,    43,    44,
      45,    46,    47,    48,    49,    50,    51,    52,    -1,    -1,
      -1,    -1,    57,    -1,    59,    -1,    -1,    -1,    -1,    64,
      65,    66,    67,    68,    69,    70,    71,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,   116,   117,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   143,    -1,
      -1,   146,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   172,   173,    -1,
      -1,    -1,    -1,    -1,    -1,   180,   181,     4,     5,     6,
       7,     8,     9,    10,    11,    12,    13,    14,    15,    16,
      17,    18,    -1,    20,    -1,    22,    23,    24,    25,    26,
      27,    28,    29,    30,    31,    32,    33,    34,    35,    36,
      37,    38,    39,    40,    41,    42,    43,    44,    45,    46,
      47,    48,    49,    50,    51,    52,    -1,    -1,    -1,    -1,
      57,    -1,    59,    -1,    -1,    -1,    -1,    64,    65,    66,
      67,    68,    69,    70,    71,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   116,
     117,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,   143,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,   172,   173,    -1,    -1,    -1,
      -1,    -1,    -1,   180,   181,     4,     5,     6,     7,     8,
       9,    10,    11,    12,    13,    14,    15,    16,    17,    18,
      -1,    20,    -1,    22,    23,    24,    25,    26,    27,    28,
      29,    30,    31,    32,    33,    34,    35,    36,    37,    38,
      39,    40,    41,    42,    43,    44,    45,    46,    47,    48,
      49,    50,    51,    52,    -1,    -1,    -1,    -1,    57,    -1,
      59,    -1,    -1,    -1,    -1,    64,    65,    66,    67,    68,
      69,    70,    71,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   116,   117,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,   143,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,   172,   173,    -1,    -1,    -1,    -1,    -1,
      -1,   180,   181,     4,     5,     6,     7,     8,     9,    10,
      11,    12,    13,    14,    15,    16,    17,    18,    -1,    20,
      -1,    22,    23,    24,    25,    26,    27,    28,    29,    30,
      31,    32,    33,    34,    35,    36,    37,    38,    39,    40,
      41,    42,    43,    44,    45,    46,    47,    48,    49,    50,
      51,    52,    -1,    -1,    -1,    -1,    57,    -1,    59,    -1,
      -1,    -1,    -1,    64,    65,    66,    67,    68,    69,    70,
      71,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,   116,   117,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,   143,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,   172,   173,    -1,    -1,    -1,    -1,    -1,    -1,   180,
     181,     4,     5,     6,     7,     8,     9,    10,    11,    12,
      13,    14,    15,    16,    17,    -1,    -1,    20,    -1,    22,
      23,    24,    25,    26,    27,    28,    29,    30,    31,    32,
      33,    34,    35,    36,    37,    38,    39,    40,    41,    42,
      43,    44,    45,    46,    47,    48,    49,    50,    51,    52,
      53,    54,    -1,    56,    57,    -1,    59,    -1,    -1,    62,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    18,    -1,   116,   117,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
     143,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    55,    -1,
      -1,    58,    -1,    60,    61,    -1,    63,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   172,
     173,    78,    -1,    80,    81,    -1,    83,   180,   181,    86,
      87,    88,    89,    90,    91,    92,    -1,    94,    95,    96,
      97,    -1,    -1,   100,   101,   102,   103,   104,   105,   106,
      -1,   108,    -1,   110,   111,   112,    -1,   114,   115,   116,
     117,   118,   119,   120,   121,   122,   123,   124,   125,   126,
     127,   128,   129,    -1,   131,   132,   133,    -1,   135,   136,
      -1,    -1,    -1,    -1,    -1,    -1,   143,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,   169,    -1,    -1,   172,   173,    -1,    -1,    -1,
     177,    -1,   179,   180,   181,   182,   183,   184,   185,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   194,     3,     4,
       5,     6,     7,     8,     9,    10,    11,    12,    13,    14,
      15,    16,    17,    18,    -1,    20,    -1,    22,    23,    24,
      25,    26,    27,    28,    29,    30,    31,    32,    33,    34,
      35,    36,    37,    38,    39,    40,    41,    42,    43,    44,
      45,    46,    47,    48,    49,    50,    51,    52,    -1,    -1,
      -1,    -1,    57,    -1,    59,    -1,    -1,    -1,    -1,    64,
      65,    66,    67,    68,    69,    70,    71,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    96,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,   116,   117,    -1,     3,     4,     5,     6,     7,     8,
       9,    10,    11,    12,    13,    14,    15,    16,    17,    18,
      -1,    20,    -1,    22,    23,    24,    25,    26,    27,    28,
      29,    30,    31,    32,    33,    34,    35,    36,    37,    38,
      39,    40,    41,    42,    43,    44,    45,    46,    47,    48,
      49,    50,    51,    52,    -1,    -1,    -1,   172,    57,    -1,
      59,    -1,   177,    -1,    -1,    64,    65,    66,    67,    68,
      69,    70,    71,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    96,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   116,   117,    -1,
       3,     4,     5,     6,     7,     8,     9,    10,    11,    12,
      13,    14,    15,    16,    17,    18,    -1,    20,    -1,    22,
      23,    24,    25,    26,    27,    28,    29,    30,    31,    32,
      33,    34,    35,    36,    37,    38,    39,    40,    41,    42,
      43,    44,    45,    46,    47,    48,    49,    50,    51,    52,
      -1,    -1,    -1,   172,    57,    -1,    59,    -1,   177,    -1,
      -1,    64,    65,    66,    67,    68,    69,    70,    71,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,   116,   117,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   172,
      -1,    -1,    -1,    -1,   177,    13,    14,    15,    16,    17,
      18,    19,    20,    21,    22,    23,    24,    25,    26,    27,
      28,    29,    30,    31,    32,    33,    34,    35,    36,    37,
      38,    39,    40,    41,    42,    43,    44,    45,    46,    47,
      48,    49,    50,    51,    52,    -1,    -1,    55,    -1,    57,
      58,    59,    60,    61,    -1,    63,    64,    65,    66,    67,
      68,    69,    70,    71,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    80,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    92,    -1,    -1,    -1,    -1,    97,
      -1,    99,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,   110,   111,   112,    -1,   114,   115,   116,   117,
     118,   119,   120,   121,   122,   123,   124,   125,   126,   127,
     128,    -1,    -1,   131,   132,   133,    -1,   135,   136,    -1,
      -1,    -1,    -1,    -1,    -1,   143,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,   169,    -1,    -1,   172,   173,    -1,    -1,    -1,   177,
      -1,   179,   180,   181,   182,   183,   184,   185,    13,    14,
      15,    16,    17,    18,    19,    20,    21,    22,    23,    24,
      25,    26,    27,    28,    29,    30,    31,    32,    33,    34,
      35,    36,    37,    38,    39,    40,    41,    42,    43,    44,
      45,    46,    47,    48,    49,    50,    51,    52,    -1,    -1,
      55,    -1,    57,    58,    59,    60,    61,    -1,    63,    64,
      65,    66,    67,    68,    69,    70,    71,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    80,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    92,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,   110,   111,   112,    -1,   114,
     115,   116,   117,   118,   119,   120,   121,   122,   123,   124,
     125,   126,   127,   128,    -1,    -1,   131,   132,   133,    -1,
     135,   136,    -1,    -1,    -1,    -1,    -1,    -1,   143,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,   169,    -1,    -1,   172,   173,    -1,
      -1,    -1,   177,    -1,   179,   180,   181,   182,   183,   184,
     185,    13,    14,    15,    16,    17,    18,    -1,    20,    -1,
      22,    23,    24,    25,    26,    27,    28,    29,    30,    31,
      32,    33,    34,    35,    36,    37,    38,    39,    40,    41,
      42,    43,    44,    45,    46,    47,    48,    49,    50,    51,
      52,    -1,    -1,    55,    -1,    57,    58,    59,    60,    61,
      -1,    63,    64,    65,    66,    67,    68,    69,    70,    71,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    79,    80,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   110,   111,
     112,    -1,   114,   115,   116,   117,   118,   119,   120,   121,
     122,   123,   124,   125,   126,   127,   128,    -1,   130,   131,
     132,   133,    -1,   135,   136,    -1,    -1,    -1,    -1,    -1,
      -1,   143,    -1,   145,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   169,    -1,   171,
     172,   173,    -1,    -1,    -1,    -1,    -1,   179,   180,   181,
     182,   183,   184,   185,    13,    14,    15,    16,    17,    18,
      -1,    20,    -1,    22,    23,    24,    25,    26,    27,    28,
      29,    30,    31,    32,    33,    34,    35,    36,    37,    38,
      39,    40,    41,    42,    43,    44,    45,    46,    47,    48,
      49,    50,    51,    52,    -1,    -1,    55,    -1,    57,    58,
      59,    60,    61,    -1,    63,    64,    65,    66,    67,    68,
      69,    70,    71,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      79,    80,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,   110,   111,   112,    -1,   114,   115,   116,   117,   118,
     119,   120,   121,   122,   123,   124,   125,   126,   127,   128,
      -1,   130,   131,   132,   133,    -1,   135,   136,    -1,    -1,
      -1,    -1,    -1,    -1,   143,    -1,   145,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
     169,    -1,    -1,   172,   173,    -1,    -1,    -1,   177,    -1,
     179,   180,   181,   182,   183,   184,   185,    13,    14,    15,
      16,    17,    18,    -1,    20,    -1,    22,    23,    24,    25,
      26,    27,    28,    29,    30,    31,    32,    33,    34,    35,
      36,    37,    38,    39,    40,    41,    42,    43,    44,    45,
      46,    47,    48,    49,    50,    51,    52,    -1,    -1,    55,
      -1,    57,    58,    59,    60,    61,    -1,    63,    64,    65,
      66,    67,    68,    69,    70,    71,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    79,    80,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,   110,   111,   112,    -1,   114,   115,
     116,   117,   118,   119,   120,   121,   122,   123,   124,   125,
     126,   127,   128,    -1,   130,   131,   132,   133,    -1,   135,
     136,    -1,    -1,    -1,    -1,    -1,    -1,   143,    -1,   145,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,   169,    -1,    -1,   172,   173,    -1,    -1,
      -1,    -1,    -1,   179,   180,   181,   182,   183,   184,   185,
      13,    14,    15,    16,    17,    18,    -1,    20,    -1,    22,
      23,    24,    25,    26,    27,    28,    29,    30,    31,    32,
      33,    34,    35,    36,    37,    38,    39,    40,    41,    42,
      43,    44,    45,    46,    47,    48,    49,    50,    51,    52,
      -1,    -1,    55,    -1,    57,    58,    59,    60,    61,    -1,
      63,    64,    65,    66,    67,    68,    69,    70,    71,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    79,    80,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   110,   111,   112,
      -1,   114,   115,   116,   117,   118,   119,   120,   121,   122,
     123,   124,   125,   126,   127,   128,    -1,   130,   131,   132,
     133,    -1,   135,   136,    -1,    -1,    -1,    -1,    -1,    -1,
     143,    -1,   145,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,   169,    -1,    -1,   172,
     173,    -1,    -1,    -1,    -1,    -1,   179,   180,   181,   182,
     183,   184,   185,    13,    14,    15,    16,    17,    18,    -1,
      20,    -1,    22,    23,    24,    25,    26,    27,    28,    29,
      30,    31,    32,    33,    34,    35,    36,    37,    38,    39,
      40,    41,    42,    43,    44,    45,    46,    47,    48,    49,
      50,    51,    52,    -1,    -1,    55,    -1,    57,    58,    59,
      60,    61,    -1,    63,    64,    65,    66,    67,    68,    69,
      70,    71,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      80,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
     110,   111,   112,    -1,   114,   115,   116,   117,   118,   119,
     120,   121,   122,   123,   124,   125,   126,   127,   128,    -1,
      -1,   131,   132,   133,    -1,   135,   136,    -1,    -1,    -1,
      -1,    -1,    -1,   143,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   169,
      -1,    -1,   172,   173,    -1,    -1,    -1,   177,    -1,   179,
     180,   181,   182,   183,   184,   185,    13,    14,    15,    16,
      17,    18,    -1,    20,    -1,    22,    23,    24,    25,    26,
      27,    28,    29,    30,    31,    32,    33,    34,    35,    36,
      37,    38,    39,    40,    41,    42,    43,    44,    45,    46,
      47,    48,    49,    50,    51,    52,    -1,    -1,    55,    -1,
      57,    58,    59,    60,    61,    -1,    63,    64,    65,    66,
      67,    68,    69,    70,    71,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    80,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,   110,   111,   112,    -1,   114,   115,   116,
     117,   118,   119,   120,   121,   122,   123,   124,   125,   126,
     127,   128,    -1,    -1,   131,   132,   133,    -1,   135,   136,
      -1,    -1,    -1,    -1,    -1,    -1,   143,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,   169,    -1,    -1,   172,   173,    -1,    -1,    -1,
     177,    -1,   179,   180,   181,   182,   183,   184,   185,    13,
      14,    15,    16,    17,    18,    -1,    20,    -1,    22,    23,
      24,    25,    26,    27,    28,    29,    30,    31,    32,    33,
      34,    35,    36,    37,    38,    39,    40,    41,    42,    43,
      44,    45,    46,    47,    48,    49,    50,    51,    52,    -1,
      -1,    55,    -1,    57,    58,    59,    60,    61,    -1,    63,
      64,    65,    66,    67,    68,    69,    70,    71,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    80,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,   110,   111,   112,    -1,
     114,   115,   116,   117,   118,   119,   120,   121,   122,   123,
     124,   125,   126,   127,   128,    -1,    -1,   131,   132,   133,
      -1,   135,   136,    -1,    -1,    -1,    -1,    -1,    -1,   143,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,   169,    -1,    -1,   172,   173,
      -1,    -1,    -1,    -1,    -1,   179,   180,   181,   182,   183,
     184,   185,    13,    14,    15,    16,    17,    18,    -1,    20,
      -1,    22,    23,    24,    25,    26,    27,    28,    29,    30,
      31,    32,    33,    34,    35,    36,    37,    38,    39,    40,
      41,    42,    43,    44,    45,    46,    47,    48,    49,    50,
      51,    52,    -1,    -1,    55,    -1,    57,    58,    59,    60,
      61,    -1,    63,    64,    65,    66,    67,    68,    69,    70,
      71,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    80,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   110,
     111,   112,    -1,   114,   115,   116,   117,   118,   119,   120,
     121,   122,   123,   124,   125,   126,   127,   128,    -1,    -1,
     131,   132,   133,    -1,   135,   136,    -1,    -1,    -1,    -1,
      -1,    -1,   143,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   169,    -1,
      -1,   172,   173,    -1,    -1,    -1,    -1,    -1,   179,   180,
     181,   182,   183,   184,   185,     4,     5,     6,     7,     8,
       9,    10,    11,    12,    13,    14,    15,    16,    17,    -1,
      -1,    20,    -1,    22,    23,    24,    25,    26,    27,    28,
      29,    30,    31,    32,    33,    34,    35,    36,    37,    38,
      39,    40,    41,    42,    43,    44,    45,    46,    47,    48,
      49,    50,    51,    52,    -1,    -1,    -1,    -1,    57,    -1,
      59,    13,    14,    15,    16,    17,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    55,    -1,    -1,    58,    -1,    60,    61,
      -1,    63,    -1,    -1,    -1,   114,    -1,   116,   117,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    80,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   110,   111,
     112,    -1,   114,   115,   116,   117,   118,   119,   120,   121,
     122,   123,   124,   125,   126,   127,   128,   176,    -1,   131,
     132,   133,    -1,   135,   136,    -1,    -1,    -1,    -1,    -1,
      -1,   143,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,   158,   159,    -1,    -1,
     162,   163,    -1,    -1,    -1,    -1,    -1,   169,   170,    -1,
     172,   173,    -1,    -1,    -1,    -1,    -1,   179,   180,   181,
     182,   183,   184,   185,     3,     4,     5,     6,     7,     8,
       9,    10,    11,    12,    13,    14,    15,    16,    17,    -1,
      -1,    20,    -1,    22,    23,    24,    25,    26,    27,    28,
      29,    30,    31,    32,    33,    34,    35,    36,    37,    38,
      39,    40,    41,    42,    43,    44,    45,    46,    47,    48,
      49,    50,    51,    52,    53,    54,    -1,    56,    57,    -1,
      59,    -1,    -1,    62,    -1,    -1,     4,     5,     6,     7,
       8,     9,    10,    11,    12,    13,    14,    15,    16,    17,
      18,    -1,    20,    -1,    22,    23,    24,    25,    26,    27,
      28,    29,    30,    31,    32,    33,    34,    35,    36,    37,
      38,    39,    40,    41,    42,    43,    44,    45,    46,    47,
      48,    49,    50,    51,    52,    -1,    -1,   116,   117,    57,
      -1,    59,    -1,    -1,    -1,    -1,    64,    65,    66,    67,
      68,    69,    70,    71,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    79,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,   172,    -1,    -1,   114,    -1,   116,   117,
     118,   119,   120,   121,   122,   123,   124,   125,    -1,    -1,
      -1,    -1,   130,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   145,   146,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,   171,   172,    13,    14,    15,    16,    17,
      18,    -1,    20,    -1,    22,    23,    24,    25,    26,    27,
      28,    29,    30,    31,    32,    33,    34,    35,    36,    37,
      38,    39,    40,    41,    42,    43,    44,    45,    46,    47,
      48,    49,    50,    51,    52,    -1,    -1,    -1,    -1,    57,
      -1,    59,    -1,    -1,    -1,    -1,    64,    65,    66,    67,
      68,    69,    70,    71,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,   114,    -1,   116,   117,
     118,   119,   120,   121,   122,   123,   124,   125,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,   143,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,   169,    -1,    -1,   172,   173,    -1,    -1,    -1,    -1,
      -1,    -1,   180,   181,     4,     5,     6,     7,     8,     9,
      10,    11,    12,    13,    14,    15,    16,    17,    18,    -1,
      20,    -1,    22,    23,    24,    25,    26,    27,    28,    29,
      30,    31,    32,    33,    34,    35,    36,    37,    38,    39,
      40,    41,    42,    43,    44,    45,    46,    47,    48,    49,
      50,    51,    52,    -1,    -1,    -1,    -1,    57,    -1,    59,
      -1,    -1,    -1,    -1,    64,    65,    66,    67,    68,    69,
      70,    71,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    79,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,   116,   117,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
     130,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,   145,   146,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,   171,   172,    13,    14,    15,    16,    17,    18,    -1,
      20,    -1,    22,    23,    24,    25,    26,    27,    28,    29,
      30,    31,    32,    33,    34,    35,    36,    37,    38,    39,
      40,    41,    42,    43,    44,    45,    46,    47,    48,    49,
      50,    51,    52,    -1,    -1,    -1,    -1,    57,    -1,    59,
      -1,    -1,    -1,    -1,    64,    65,    66,    67,    68,    69,
      70,    71,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,   114,    -1,   116,   117,   118,   119,
     120,   121,   122,   123,   124,   125,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,   143,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,   172,   173,    -1,    -1,    -1,    -1,    -1,    -1,
     180,   181,     4,     5,     6,     7,     8,     9,    10,    11,
      12,    13,    14,    15,    16,    17,    18,    -1,    20,    -1,
      22,    23,    24,    25,    26,    27,    28,    29,    30,    31,
      32,    33,    34,    35,    36,    37,    38,    39,    40,    41,
      42,    43,    44,    45,    46,    47,    48,    49,    50,    51,
      52,    -1,    -1,    -1,    -1,    57,    -1,    59,    -1,    -1,
      -1,    -1,    64,    65,    66,    67,    68,    69,    70,    71,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    79,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,   116,   117,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   130,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,   145,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,     4,     5,     6,     7,     8,     9,    10,
      11,    12,    13,    14,    15,    16,    17,    18,    -1,    20,
     172,    22,    23,    24,    25,    26,    27,    28,    29,    30,
      31,    32,    33,    34,    35,    36,    37,    38,    39,    40,
      41,    42,    43,    44,    45,    46,    47,    48,    49,    50,
      51,    52,    -1,    -1,    -1,    -1,    57,    -1,    59,    -1,
      -1,    -1,    -1,    64,    65,    66,    67,    68,    69,    70,
      71,    -1,    -1,    13,    14,    15,    16,    17,    18,    -1,
      20,    -1,    22,    23,    24,    25,    26,    27,    28,    29,
      30,    31,    32,    33,    34,    35,    36,    37,    38,    39,
      40,    41,    42,    43,    44,    45,    46,    47,    48,    49,
      50,    51,    52,    -1,    -1,   116,   117,    57,    -1,    59,
      -1,    -1,    -1,    -1,    64,    65,    66,    67,    68,    69,
      70,    71,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    79,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,   172,    -1,    -1,    -1,    -1,   116,   117,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
     130,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,   143,    -1,   145,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,   172,   173,    -1,    -1,    -1,    -1,    -1,    -1,
     180,   181,    13,    14,    15,    16,    17,    18,    -1,    20,
      -1,    22,    23,    24,    25,    26,    27,    28,    29,    30,
      31,    32,    33,    34,    35,    36,    37,    38,    39,    40,
      41,    42,    43,    44,    45,    46,    47,    48,    49,    50,
      51,    52,    -1,    -1,    -1,    -1,    57,    -1,    59,    -1,
      -1,    -1,    -1,    64,    65,    66,    67,    68,    69,    70,
      71,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    79,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,   116,   117,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   130,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,   143,    -1,   145,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,   172,   173,    -1,    -1,    -1,    -1,    -1,    -1,   180,
     181,    13,    14,    15,    16,    17,    18,    -1,    20,    -1,
      22,    23,    24,    25,    26,    27,    28,    29,    30,    31,
      32,    33,    34,    35,    36,    37,    38,    39,    40,    41,
      42,    43,    44,    45,    46,    47,    48,    49,    50,    51,
      52,    -1,    -1,    -1,    -1,    57,    -1,    59,    -1,    -1,
      -1,    -1,    64,    65,    66,    67,    68,    69,    70,    71,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    79,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,   116,   117,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   130,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,   143,    -1,   145,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
     172,   173,    -1,    -1,    -1,    -1,    -1,    -1,   180,   181,
      13,    14,    15,    16,    17,    18,    -1,    20,    -1,    22,
      23,    24,    25,    26,    27,    28,    29,    30,    31,    32,
      33,    34,    35,    36,    37,    38,    39,    40,    41,    42,
      43,    44,    45,    46,    47,    48,    49,    50,    51,    52,
      -1,    -1,    -1,    -1,    57,    -1,    59,    -1,    -1,    -1,
      -1,    64,    65,    66,    67,    68,    69,    70,    71,    -1,
      -1,    13,    14,    15,    16,    17,    18,    -1,    20,    -1,
      22,    23,    24,    25,    26,    27,    28,    29,    30,    31,
      32,    33,    34,    35,    36,    37,    38,    39,    40,    41,
      42,    43,    44,    45,    46,    47,    48,    49,    50,    51,
      52,    -1,    -1,   116,   117,    57,    -1,    59,    -1,    -1,
      -1,    -1,    64,    65,    66,    67,    68,    69,    70,    71,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
     143,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   171,   172,
     173,    -1,    -1,    -1,   116,   117,    -1,   180,   181,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,   143,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   169,    -1,    -1,
     172,   173,    -1,    -1,    -1,    -1,    -1,    -1,   180,   181,
      13,    14,    15,    16,    17,    18,    -1,    20,    -1,    22,
      23,    24,    25,    26,    27,    28,    29,    30,    31,    32,
      33,    34,    35,    36,    37,    38,    39,    40,    41,    42,
      43,    44,    45,    46,    47,    48,    49,    50,    51,    52,
      -1,    -1,    -1,    -1,    57,    -1,    59,    -1,    -1,    -1,
      -1,    64,    65,    66,    67,    68,    69,    70,    71,    -1,
      -1,    13,    14,    15,    16,    17,    18,    -1,    20,    -1,
      22,    23,    24,    25,    26,    27,    28,    29,    30,    31,
      32,    33,    34,    35,    36,    37,    38,    39,    40,    41,
      42,    43,    44,    45,    46,    47,    48,    49,    50,    51,
      52,    -1,    -1,   116,   117,    57,    -1,    59,    -1,    -1,
      -1,    -1,    64,    65,    66,    67,    68,    69,    70,    71,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
     143,    -1,    -1,    85,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,   169,    -1,    -1,   172,
     173,    -1,    -1,    -1,   116,   117,    -1,   180,   181,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,   143,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
     172,   173,    -1,    -1,    -1,    -1,    -1,    -1,   180,   181,
      13,    14,    15,    16,    17,    18,    -1,    20,    -1,    22,
      23,    24,    25,    26,    27,    28,    29,    30,    31,    32,
      33,    34,    35,    36,    37,    38,    39,    40,    41,    42,
      43,    44,    45,    46,    47,    48,    49,    50,    51,    52,
      -1,    -1,    -1,    -1,    57,    -1,    59,    -1,    -1,    -1,
      -1,    64,    65,    66,    67,    68,    69,    70,    71,    -1,
      -1,    13,    14,    15,    16,    17,    18,    -1,    20,    -1,
      22,    23,    24,    25,    26,    27,    28,    29,    30,    31,
      32,    33,    34,    35,    36,    37,    38,    39,    40,    41,
      42,    43,    44,    45,    46,    47,    48,    49,    50,    51,
      52,    -1,    -1,   116,   117,    57,    -1,    59,    -1,    -1,
      -1,    -1,    64,    65,    66,    67,    68,    69,    70,    71,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
     143,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   172,
     173,    -1,    -1,    -1,   116,   117,    -1,   180,   181,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,   143,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
     172,   173,    -1,    -1,    -1,    -1,    -1,    -1,   180,   181,
      13,    14,    15,    16,    17,    18,    -1,    20,    -1,    22,
      23,    24,    25,    26,    27,    28,    29,    30,    31,    32,
      33,    34,    35,    36,    37,    38,    39,    40,    41,    42,
      43,    44,    45,    46,    47,    48,    49,    50,    51,    52,
      -1,    -1,    -1,    -1,    57,    -1,    59,    -1,    -1,    -1,
      -1,    64,    65,    66,    67,    68,    69,    70,    71,    -1,
      -1,    13,    14,    15,    16,    17,    18,    -1,    20,    -1,
      22,    23,    24,    25,    26,    27,    28,    29,    30,    31,
      32,    33,    34,    35,    36,    37,    38,    39,    40,    41,
      42,    43,    44,    45,    46,    47,    48,    49,    50,    51,
      52,    -1,    -1,   116,   117,    57,    -1,    59,    -1,    -1,
      -1,    -1,    64,    65,    66,    67,    68,    69,    70,    71,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
     143,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   172,
     173,    -1,    -1,    -1,   116,   117,    -1,   180,   181,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,   143,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
     172,   173,    -1,    -1,    -1,    -1,    -1,    -1,   180,   181,
      13,    14,    15,    16,    17,    18,    -1,    20,    -1,    22,
      23,    24,    25,    26,    27,    28,    29,    30,    31,    32,
      33,    34,    35,    36,    37,    38,    39,    40,    41,    42,
      43,    44,    45,    46,    47,    48,    49,    50,    51,    52,
      -1,    -1,    -1,    -1,    57,    -1,    59,    -1,    -1,    -1,
      -1,    64,    65,    66,    67,    68,    69,    70,    71,    -1,
      -1,    13,    14,    15,    16,    17,    18,    -1,    20,    -1,
      22,    23,    24,    25,    26,    27,    28,    29,    30,    31,
      32,    33,    34,    35,    36,    37,    38,    39,    40,    41,
      42,    43,    44,    45,    46,    47,    48,    49,    50,    51,
      52,    -1,    -1,   116,   117,    57,    -1,    59,    -1,    -1,
      -1,    -1,    64,    65,    66,    67,    68,    69,    70,    71,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
     143,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   172,
     173,    -1,    -1,    -1,   116,   117,    -1,   180,   181,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,   143,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
     172,   173,    -1,    -1,    -1,    -1,    -1,    -1,   180,   181,
      13,    14,    15,    16,    17,    18,    -1,    20,    -1,    22,
      23,    24,    25,    26,    27,    28,    29,    30,    31,    32,
      33,    34,    35,    36,    37,    38,    39,    40,    41,    42,
      43,    44,    45,    46,    47,    48,    49,    50,    51,    52,
      -1,    -1,    -1,    -1,    57,    -1,    59,    -1,    -1,    -1,
      -1,    64,    65,    66,    67,    68,    69,    70,    71,    -1,
      -1,    13,    14,    15,    16,    17,    18,    -1,    20,    -1,
      22,    23,    24,    25,    26,    27,    28,    29,    30,    31,
      32,    33,    34,    35,    36,    37,    38,    39,    40,    41,
      42,    43,    44,    45,    46,    47,    48,    49,    50,    51,
      52,    -1,    -1,   116,   117,    57,    -1,    59,    -1,    -1,
      -1,    -1,    64,    65,    66,    67,    68,    69,    70,    71,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
     143,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   172,
     173,    -1,    -1,    -1,   116,   117,    -1,   180,   181,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,   143,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
     172,   173,    -1,    -1,    -1,    -1,    -1,    -1,   180,   181,
       4,     5,     6,     7,     8,     9,    10,    11,    12,    13,
      14,    15,    16,    17,    -1,    -1,    20,    -1,    22,    23,
      24,    25,    26,    27,    28,    29,    30,    31,    32,    33,
      34,    35,    36,    37,    38,    39,    40,    41,    42,    43,
      44,    45,    46,    47,    48,    49,    50,    51,    52,    53,
      54,    -1,    56,    57,    -1,    59,    -1,    -1,    62,    -1,
      -1,    -1,    -1,    13,    14,    15,    16,    17,    18,    -1,
      20,    -1,    22,    23,    24,    25,    26,    27,    28,    29,
      30,    31,    32,    33,    34,    35,    36,    37,    38,    39,
      40,    41,    42,    43,    44,    45,    46,    47,    48,    49,
      50,    51,    52,    -1,    -1,    -1,    -1,    57,    -1,    59,
      -1,    -1,   116,   117,    64,    65,    66,    67,    68,    69,
      70,    71,    -1,    -1,    -1,    13,    14,    15,    16,    17,
      18,    -1,    20,    -1,    22,    23,    24,    25,    26,    27,
      28,    29,    30,    31,    32,    33,    34,    35,    36,    37,
      38,    39,    40,    41,    42,    43,    44,    45,    46,    47,
      48,    49,    50,    51,    52,    -1,   116,   117,   172,    57,
      -1,    59,    -1,    -1,    -1,    -1,    64,    65,    66,    67,
      68,    69,    70,    71,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,   143,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,   172,   173,    -1,    -1,    -1,    -1,   116,   117,
     180,   181,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,   143,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,   172,   173,    -1,    -1,    -1,    -1,
      -1,    -1,   180,   181,    13,    14,    15,    16,    17,    18,
      -1,    20,    -1,    22,    23,    24,    25,    26,    27,    28,
      29,    30,    31,    32,    33,    34,    35,    36,    37,    38,
      39,    40,    41,    42,    43,    44,    45,    46,    47,    48,
      49,    50,    51,    52,    -1,    -1,    -1,    -1,    57,    -1,
      59,    -1,    -1,    -1,    -1,    64,    65,    66,    67,    68,
      69,    70,    71,    -1,    -1,    13,    14,    15,    16,    17,
      18,    -1,    20,    -1,    22,    23,    24,    25,    26,    27,
      28,    29,    30,    31,    32,    33,    34,    35,    36,    37,
      38,    39,    40,    41,    42,    43,    44,    45,    46,    47,
      48,    49,    50,    51,    52,    -1,    -1,   116,   117,    57,
      -1,    59,    -1,    -1,    -1,    -1,    64,    65,    66,    67,
      68,    69,    70,    71,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,   143,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,   172,   173,    -1,    -1,    -1,   116,   117,
      -1,   180,   181,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,   143,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,   172,   173,    -1,    -1,    -1,    -1,
      -1,    -1,   180,   181,    13,    14,    15,    16,    17,    18,
      -1,    20,    -1,    22,    23,    24,    25,    26,    27,    28,
      29,    30,    31,    32,    33,    34,    35,    36,    37,    38,
      39,    40,    41,    42,    43,    44,    45,    46,    47,    48,
      49,    50,    51,    52,    -1,    -1,    -1,    -1,    57,    -1,
      59,    -1,    -1,    -1,    -1,    64,    65,    66,    67,    68,
      69,    70,    71,    -1,    -1,    13,    14,    15,    16,    17,
      18,    -1,    20,    -1,    22,    23,    24,    25,    26,    27,
      28,    29,    30,    31,    32,    33,    34,    35,    36,    37,
      38,    39,    40,    41,    42,    43,    44,    45,    46,    47,
      48,    49,    50,    51,    52,    -1,    -1,   116,   117,    57,
      -1,    59,    -1,    -1,    -1,    -1,    64,    65,    66,    67,
      68,    69,    70,    71,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,   143,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,   172,   173,    -1,    -1,    -1,   116,   117,
      -1,   180,   181,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,   143,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,   172,    -1,    -1,    13,    14,    15,
      16,    17,   180,   181,    20,    -1,    22,    23,    24,    25,
      26,    27,    28,    29,    30,    31,    32,    33,    34,    35,
      36,    37,    38,    39,    40,    41,    42,    43,    44,    45,
      46,    47,    48,    49,    50,    51,    52,    53,    54,    -1,
      56,    57,    -1,    59,    -1,    -1,    62,    13,    14,    15,
      16,    17,    -1,    -1,    20,    -1,    22,    23,    24,    25,
      26,    27,    28,    29,    30,    31,    32,    33,    34,    35,
      36,    37,    38,    39,    40,    41,    42,    43,    44,    45,
      46,    47,    48,    49,    50,    51,    52,    53,    54,    -1,
      56,    57,    -1,    59,    -1,    -1,    62,    -1,    -1,    -1,
     116,   117,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   143,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
     116,   117,    -1,    -1,    -1,    -1,   172,   173,    -1,    -1,
      -1,    -1,    -1,    -1,   180,   181,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   143,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,   172,   173,    -1,    13,
      14,    15,    16,    17,   180,   181,    20,    -1,    22,    23,
      24,    25,    26,    27,    28,    29,    30,    31,    32,    33,
      34,    35,    36,    37,    38,    39,    40,    41,    42,    43,
      44,    45,    46,    47,    48,    49,    50,    51,    52,    53,
      54,    -1,    56,    57,    -1,    59,    -1,    -1,    62,    20,
      -1,    22,    23,    24,    25,    26,    27,    28,    29,    30,
      31,    32,    33,    34,    35,    36,    37,    38,    39,    40,
      41,    42,    43,    44,    45,    46,    47,    48,    49,    50,
      51,    52,    -1,    -1,    55,    -1,    57,    58,    59,    60,
      61,    -1,    63,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,   116,   117,    -1,    -1,    -1,    -1,    -1,    80,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   143,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   110,
     111,   112,    -1,   114,   115,   116,   117,   118,   119,   120,
     121,   122,   123,   124,   125,   126,   127,   128,   172,    -1,
     131,   132,   133,    -1,   135,   136,   180,   181,    -1,    -1,
      -1,    -1,   143,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   169,    -1,
      -1,   172,   173,   174,    -1,    -1,    -1,    -1,   179,   180,
     181,   182,   183,   184,   185,    20,    -1,    22,    23,    24,
      25,    26,    27,    28,    29,    30,    31,    32,    33,    34,
      35,    36,    37,    38,    39,    40,    41,    42,    43,    44,
      45,    46,    47,    48,    49,    50,    51,    52,    -1,    -1,
      55,    -1,    57,    58,    59,    60,    61,    -1,    63,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    80,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,   110,   111,   112,    -1,   114,
     115,   116,   117,   118,   119,   120,   121,   122,   123,   124,
     125,   126,   127,   128,    -1,    -1,   131,   132,   133,    -1,
     135,   136,    -1,    -1,    -1,    -1,    -1,    -1,   143,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,   169,    -1,    -1,   172,   173,    -1,
      -1,    -1,    -1,    -1,   179,   180,   181,   182,   183,   184,
     185,    13,    14,    15,    16,    17,    18,    -1,    20,    -1,
      22,    23,    24,    25,    26,    27,    28,    29,    30,    31,
      32,    33,    34,    35,    36,    37,    38,    39,    40,    41,
      42,    43,    44,    45,    46,    47,    48,    49,    50,    51,
      52,    -1,    -1,    -1,    -1,    57,    -1,    59,    -1,    -1,
      -1,    -1,    64,    65,    66,    67,    68,    69,    70,    71,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    79,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,   116,   117,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   130,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,   145,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    13,    14,    15,    16,    17,    18,    -1,    20,
     172,    22,    23,    24,    25,    26,    27,    28,    29,    30,
      31,    32,    33,    34,    35,    36,    37,    38,    39,    40,
      41,    42,    43,    44,    45,    46,    47,    48,    49,    50,
      51,    52,    -1,    -1,    -1,    -1,    57,    -1,    59,    -1,
      -1,    -1,    -1,    64,    65,    66,    67,    68,    69,    70,
      71,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    79,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,   116,   117,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   130,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,   145,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    13,    14,    15,    16,    17,    -1,    -1,
      20,   172,    22,    23,    24,    25,    26,    27,    28,    29,
      30,    31,    32,    33,    34,    35,    36,    37,    38,    39,
      40,    41,    42,    43,    44,    45,    46,    47,    48,    49,
      50,    51,    52,    53,    54,    -1,    56,    57,    -1,    59,
      -1,    -1,    62,    13,    14,    15,    16,    17,    -1,    -1,
      20,    -1,    22,    23,    24,    25,    26,    27,    28,    29,
      30,    31,    32,    33,    34,    35,    36,    37,    38,    39,
      40,    41,    42,    43,    44,    45,    46,    47,    48,    49,
      50,    51,    52,    -1,    -1,    -1,    -1,    57,    -1,    59,
      -1,    -1,    -1,    -1,    -1,    -1,   116,   117,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    79,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    55,    -1,    -1,
      58,    -1,    60,    61,    -1,    63,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    80,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,   172,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
     130,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,   110,   111,   112,   145,   114,   115,   116,   117,
     118,   119,   120,   121,   122,   123,   124,   125,   126,   127,
     128,    -1,    -1,   131,   132,   133,    -1,   135,   136,    -1,
      -1,    55,    -1,    -1,    58,   143,    60,    61,    -1,    63,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
     158,   159,    -1,    -1,   162,   163,    80,    -1,    -1,    -1,
      -1,   169,   170,    -1,   172,   173,    -1,    -1,    -1,    -1,
      -1,   179,   180,   181,   182,   183,   184,   185,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,   110,   111,   112,    -1,
     114,   115,   116,   117,   118,   119,   120,   121,   122,   123,
     124,   125,   126,   127,   128,    -1,    -1,   131,   132,   133,
      55,   135,   136,    58,    -1,    60,    61,    -1,    63,   143,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    80,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,   169,   170,    -1,   172,   173,
      -1,   175,    -1,    -1,    -1,   179,   180,   181,   182,   183,
     184,   185,    -1,    -1,    -1,   110,   111,   112,    -1,   114,
     115,   116,   117,   118,   119,   120,   121,   122,   123,   124,
     125,   126,   127,   128,    -1,    -1,   131,   132,   133,    55,
     135,   136,    58,    -1,    60,    61,    -1,    63,   143,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    80,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,   169,   170,    -1,   172,   173,    -1,
      -1,    -1,   177,    -1,   179,   180,   181,   182,   183,   184,
     185,    -1,    -1,    -1,   110,   111,   112,    -1,   114,   115,
     116,   117,   118,   119,   120,   121,   122,   123,   124,   125,
     126,   127,   128,    -1,    -1,   131,   132,   133,    55,   135,
     136,    58,    -1,    60,    61,    -1,    63,   143,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    80,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,   169,   170,    -1,   172,   173,    -1,    -1,
      -1,   177,    -1,   179,   180,   181,   182,   183,   184,   185,
      -1,    -1,    -1,   110,   111,   112,    -1,   114,   115,   116,
     117,   118,   119,   120,   121,   122,   123,   124,   125,   126,
     127,   128,    -1,    -1,   131,   132,   133,    55,   135,   136,
      58,    -1,    60,    61,    -1,    63,   143,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    80,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,   169,   170,    -1,   172,   173,   174,    -1,    -1,
      -1,    -1,   179,   180,   181,   182,   183,   184,   185,    -1,
      -1,    -1,   110,   111,   112,    -1,   114,   115,   116,   117,
     118,   119,   120,   121,   122,   123,   124,   125,   126,   127,
     128,    -1,    -1,   131,   132,   133,    55,   135,   136,    58,
      -1,    60,    61,    -1,    63,   143,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    80,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,   169,    -1,    -1,   172,   173,    -1,    -1,    -1,   177,
      -1,   179,   180,   181,   182,   183,   184,   185,    -1,    -1,
      -1,   110,   111,   112,    -1,   114,   115,   116,   117,   118,
     119,   120,   121,   122,   123,   124,   125,   126,   127,   128,
      -1,    -1,   131,   132,   133,    55,   135,   136,    58,    -1,
      60,    61,    -1,    63,   143,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      80,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
     169,    -1,    -1,   172,   173,    -1,    -1,    -1,   177,    -1,
     179,   180,   181,   182,   183,   184,   185,    -1,    -1,    -1,
     110,   111,   112,    -1,   114,   115,   116,   117,   118,   119,
     120,   121,   122,   123,   124,   125,   126,   127,   128,    -1,
      -1,   131,   132,   133,    55,   135,   136,    58,    -1,    60,
      61,    -1,    63,   143,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    80,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   169,
     170,    -1,   172,   173,    -1,    -1,    -1,    -1,    -1,   179,
     180,   181,   182,   183,   184,   185,    -1,    -1,    -1,   110,
     111,   112,    -1,   114,   115,   116,   117,   118,   119,   120,
     121,   122,   123,   124,   125,   126,   127,   128,    -1,    -1,
     131,   132,   133,    55,   135,   136,    58,    -1,    60,    61,
      -1,    63,   143,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    80,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   169,    -1,
      -1,   172,   173,    -1,    -1,   176,    -1,    -1,   179,   180,
     181,   182,   183,   184,   185,    -1,    -1,    -1,   110,   111,
     112,    -1,   114,   115,   116,   117,   118,   119,   120,   121,
     122,   123,   124,   125,   126,   127,   128,    -1,    -1,   131,
     132,   133,    55,   135,   136,    58,    -1,    60,    61,    -1,
      63,   143,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    80,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   169,    -1,    -1,
     172,   173,   174,    -1,    -1,    -1,    -1,   179,   180,   181,
     182,   183,   184,   185,    -1,    -1,    -1,   110,   111,   112,
      -1,   114,   115,   116,   117,   118,   119,   120,   121,   122,
     123,   124,   125,   126,   127,   128,    -1,    -1,   131,   132,
     133,    55,   135,   136,    58,    -1,    60,    61,    -1,    63,
     143,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    80,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,   169,    -1,    -1,   172,
     173,   174,    -1,    -1,    -1,    -1,   179,   180,   181,   182,
     183,   184,   185,    -1,    -1,    -1,   110,   111,   112,    -1,
     114,   115,   116,   117,   118,   119,   120,   121,   122,   123,
     124,   125,   126,   127,   128,    -1,    -1,   131,   132,   133,
      55,   135,   136,    58,    -1,    60,    61,    -1,    63,   143,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    80,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,   169,   170,    -1,   172,   173,
      -1,    -1,    -1,    -1,    -1,   179,   180,   181,   182,   183,
     184,   185,    -1,    -1,    -1,   110,   111,   112,    -1,   114,
     115,   116,   117,   118,   119,   120,   121,   122,   123,   124,
     125,   126,   127,   128,    -1,    -1,   131,   132,   133,    55,
     135,   136,    58,    -1,    60,    61,    -1,    63,   143,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    80,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,   169,    -1,    -1,   172,   173,   174,
      -1,    -1,    -1,    -1,   179,   180,   181,   182,   183,   184,
     185,    -1,    -1,    -1,   110,   111,   112,    -1,   114,   115,
     116,   117,   118,   119,   120,   121,   122,   123,   124,   125,
     126,   127,   128,    -1,    -1,   131,   132,   133,    55,   135,
     136,    58,    -1,    60,    61,    -1,    63,   143,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    80,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,   169,    -1,    -1,   172,   173,    -1,    -1,
      -1,   177,    -1,   179,   180,   181,   182,   183,   184,   185,
      -1,    -1,    -1,   110,   111,   112,    -1,   114,   115,   116,
     117,   118,   119,   120,   121,   122,   123,   124,   125,   126,
     127,   128,    -1,    -1,   131,   132,   133,    55,   135,   136,
      58,    -1,    60,    61,    -1,    63,   143,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    80,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,   169,    -1,    -1,   172,   173,    -1,    -1,    -1,
     177,    -1,   179,   180,   181,   182,   183,   184,   185,    -1,
      -1,    -1,   110,   111,   112,    -1,   114,   115,   116,   117,
     118,   119,   120,   121,   122,   123,   124,   125,   126,   127,
     128,    -1,    -1,   131,   132,   133,    55,   135,   136,    58,
      -1,    60,    61,    -1,    63,   143,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    80,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,   169,    -1,   171,   172,   173,    -1,    -1,    -1,    -1,
      -1,   179,   180,   181,   182,   183,   184,   185,    -1,    -1,
      -1,   110,   111,   112,    -1,   114,   115,   116,   117,   118,
     119,   120,   121,   122,   123,   124,   125,   126,   127,   128,
      -1,    -1,   131,   132,   133,    55,   135,   136,    58,    -1,
      60,    61,    -1,    63,   143,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      80,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
     169,   170,    -1,   172,   173,    -1,    -1,    -1,    -1,    -1,
     179,   180,   181,   182,   183,   184,   185,    -1,    -1,    -1,
     110,   111,   112,    -1,   114,   115,   116,   117,   118,   119,
     120,   121,   122,   123,   124,   125,   126,   127,   128,    -1,
      -1,   131,   132,   133,    -1,   135,   136,    -1,    -1,    55,
      -1,    -1,    58,   143,    60,    61,    -1,    63,    64,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    80,    -1,    -1,    -1,    -1,   169,
     170,    -1,   172,   173,    -1,    -1,    -1,    -1,    -1,   179,
     180,   181,   182,   183,   184,   185,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,   110,   111,   112,    -1,   114,   115,
     116,   117,   118,   119,   120,   121,   122,   123,   124,   125,
     126,   127,   128,    -1,    -1,   131,   132,   133,    55,   135,
     136,    58,    -1,    60,    61,    -1,    63,   143,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    80,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,   169,    -1,    -1,   172,   173,    -1,    -1,
      -1,    -1,    -1,   179,   180,   181,   182,   183,   184,   185,
      -1,    -1,    -1,   110,   111,   112,    -1,   114,   115,   116,
     117,   118,   119,   120,   121,   122,   123,   124,   125,   126,
     127,   128,    -1,    -1,   131,   132,   133,    55,   135,   136,
      58,    -1,    60,    61,    -1,    63,   143,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    80,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,   169,   170,    -1,   172,   173,    -1,    -1,    -1,
      -1,    -1,   179,   180,   181,   182,   183,   184,   185,    -1,
      -1,    -1,   110,   111,   112,    -1,   114,   115,   116,   117,
     118,   119,   120,   121,   122,   123,   124,   125,   126,   127,
     128,    -1,    -1,   131,   132,   133,    55,   135,   136,    58,
      -1,    60,    61,    -1,    63,   143,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    80,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,   169,   170,    -1,   172,   173,    -1,    -1,    -1,    -1,
      -1,   179,   180,   181,   182,   183,   184,   185,    -1,    -1,
      -1,   110,   111,   112,    -1,   114,   115,   116,   117,   118,
     119,   120,   121,   122,   123,   124,   125,   126,   127,   128,
      -1,    -1,   131,   132,   133,    55,   135,   136,    58,    -1,
      60,    61,    -1,    63,   143,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      80,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
     169,   170,    -1,   172,   173,    -1,    -1,    -1,    -1,    -1,
     179,   180,   181,   182,   183,   184,   185,    -1,    -1,    -1,
     110,   111,   112,    -1,   114,   115,   116,   117,   118,   119,
     120,   121,   122,   123,   124,   125,   126,   127,   128,    -1,
      -1,   131,   132,   133,    55,   135,   136,    58,    -1,    60,
      61,    -1,    63,   143,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    80,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   169,
     170,    -1,   172,   173,    -1,    -1,    -1,    -1,    -1,   179,
     180,   181,   182,   183,   184,   185,    -1,    -1,    -1,   110,
     111,   112,    -1,   114,   115,   116,   117,   118,   119,   120,
     121,   122,   123,   124,   125,   126,   127,   128,    -1,    -1,
     131,   132,   133,    55,   135,   136,    58,    -1,    60,    61,
      -1,    63,   143,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    80,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   169,   170,
      -1,   172,   173,    -1,    -1,    -1,    -1,    -1,   179,   180,
     181,   182,   183,   184,   185,    -1,    -1,    -1,   110,   111,
     112,    -1,   114,   115,   116,   117,   118,   119,   120,   121,
     122,   123,   124,   125,   126,   127,   128,    -1,    -1,   131,
     132,   133,    55,   135,   136,    58,    -1,    60,    61,    -1,
      63,   143,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    80,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   169,   170,    -1,
     172,   173,    -1,    -1,    -1,    -1,    -1,   179,   180,   181,
     182,   183,   184,   185,    -1,    -1,    -1,   110,   111,   112,
      -1,   114,   115,   116,   117,   118,   119,   120,   121,   122,
     123,   124,   125,   126,   127,   128,    -1,    -1,   131,   132,
     133,    55,   135,   136,    58,    -1,    60,    61,    -1,    63,
     143,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    80,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,   169,   170,    -1,   172,
     173,    -1,    -1,    -1,    -1,    -1,   179,   180,   181,   182,
     183,   184,   185,    -1,    -1,    -1,   110,   111,   112,    -1,
     114,   115,   116,   117,   118,   119,   120,   121,   122,   123,
     124,   125,   126,   127,   128,    -1,    -1,   131,   132,   133,
      55,   135,   136,    58,    -1,    60,    61,    -1,    63,   143,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    80,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,   169,   170,    -1,   172,   173,
      -1,    -1,    -1,    -1,    -1,   179,   180,   181,   182,   183,
     184,   185,    -1,    -1,    -1,   110,   111,   112,    -1,   114,
     115,   116,   117,   118,   119,   120,   121,   122,   123,   124,
     125,   126,   127,   128,    -1,    -1,   131,   132,   133,    55,
     135,   136,    58,    -1,    60,    61,    -1,    63,   143,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    80,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,   169,   170,    -1,   172,   173,    -1,
      -1,    -1,    -1,    -1,   179,   180,   181,   182,   183,   184,
     185,    -1,    -1,    -1,   110,   111,   112,    -1,   114,   115,
     116,   117,   118,   119,   120,   121,   122,   123,   124,   125,
     126,   127,   128,    -1,    -1,   131,   132,   133,    55,   135,
     136,    58,    -1,    60,    61,    -1,    63,   143,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    80,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,   169,   170,    -1,   172,   173,    -1,    -1,
      -1,    -1,    -1,   179,   180,   181,   182,   183,   184,   185,
      -1,    -1,    -1,   110,   111,   112,    -1,   114,   115,   116,
     117,   118,   119,   120,   121,   122,   123,   124,   125,   126,
     127,   128,    -1,    -1,   131,   132,   133,    55,   135,   136,
      58,    -1,    60,    61,    -1,    63,   143,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    80,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,   169,   170,    -1,   172,   173,    -1,    -1,    -1,
      -1,    -1,   179,   180,   181,   182,   183,   184,   185,    -1,
      -1,    -1,   110,   111,   112,    -1,   114,   115,   116,   117,
     118,   119,   120,   121,   122,   123,   124,   125,   126,   127,
     128,    -1,    -1,   131,   132,   133,    55,   135,   136,    58,
      -1,    60,    61,    -1,    63,   143,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    80,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,   169,   170,    -1,   172,   173,    -1,    -1,    -1,    -1,
      -1,   179,   180,   181,   182,   183,   184,   185,    -1,    -1,
      -1,   110,   111,   112,    -1,   114,   115,   116,   117,   118,
     119,   120,   121,   122,   123,   124,   125,   126,   127,   128,
      -1,    -1,   131,   132,   133,    55,   135,   136,    58,    -1,
      60,    61,    -1,    63,   143,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      80,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
     169,   170,    -1,   172,   173,    -1,    -1,    -1,    -1,    -1,
     179,   180,   181,   182,   183,   184,   185,    -1,    -1,    -1,
     110,   111,   112,    -1,   114,   115,   116,   117,   118,   119,
     120,   121,   122,   123,   124,   125,   126,   127,   128,    -1,
      -1,   131,   132,   133,    55,   135,   136,    58,    -1,    60,
      61,    -1,    63,   143,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    80,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   169,
      -1,    -1,   172,   173,    -1,    -1,    -1,    -1,    -1,   179,
     180,   181,   182,   183,   184,   185,    -1,    -1,    -1,   110,
     111,   112,    -1,   114,   115,   116,   117,   118,   119,   120,
     121,   122,   123,   124,   125,   126,   127,   128,    -1,    -1,
     131,   132,   133,    55,   135,   136,    58,    -1,    60,    61,
      -1,    63,   143,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    80,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   169,    -1,
      -1,   172,   173,    -1,    -1,    -1,    -1,    -1,   179,   180,
     181,   182,   183,   184,   185,    -1,    -1,    -1,   110,   111,
     112,    -1,   114,   115,   116,   117,   118,   119,   120,   121,
     122,   123,   124,   125,   126,   127,   128,    -1,    -1,   131,
     132,   133,    55,   135,   136,    58,    -1,    60,    61,    -1,
      63,   143,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    80,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   169,    -1,    -1,
     172,   173,    -1,    -1,    -1,    -1,    -1,   179,   180,   181,
     182,   183,   184,   185,    -1,    -1,    -1,   110,   111,   112,
      -1,   114,   115,   116,   117,   118,   119,   120,   121,   122,
     123,   124,   125,   126,   127,   128,    -1,    -1,   131,   132,
     133,    55,   135,   136,    58,    -1,    60,    61,    -1,    63,
     143,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    80,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,   169,    -1,    -1,   172,
     173,    -1,    -1,    -1,    -1,    -1,   179,   180,   181,   182,
     183,   184,   185,    -1,    -1,    -1,   110,   111,   112,    -1,
     114,   115,   116,   117,   118,   119,   120,   121,   122,   123,
     124,   125,   126,   127,   128,    -1,    -1,   131,   132,   133,
      55,   135,   136,    58,    -1,    60,    61,    -1,    63,   143,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    80,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,   169,    -1,    -1,   172,   173,
      -1,    -1,    -1,    -1,    -1,   179,   180,   181,   182,   183,
     184,   185,    -1,    -1,    -1,   110,   111,   112,    -1,   114,
     115,   116,   117,   118,   119,   120,   121,   122,   123,   124,
     125,   126,   127,   128,    -1,    -1,   131,   132,   133,    55,
     135,   136,    58,    -1,    60,    61,    -1,    63,   143,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    80,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,   169,    -1,    -1,   172,   173,    -1,
      -1,    -1,    -1,    -1,   179,   180,   181,   182,   183,   184,
     185,    -1,    -1,    -1,   110,   111,   112,    -1,   114,   115,
     116,   117,   118,   119,   120,   121,   122,   123,   124,   125,
     126,   127,   128,    -1,    -1,   131,   132,   133,    -1,   135,
     136,    -1,    -1,    -1,    -1,    -1,    -1,   143,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,   169,    -1,    -1,   172,   173,    -1,    -1,
      -1,    -1,    -1,   179,   180,   181,   182,   183,   184,   185,
       4,     5,     6,     7,     8,     9,    10,    11,    12,    13,
      14,    15,    16,    17,    -1,    -1,    20,    -1,    22,    23,
      24,    25,    26,    27,    28,    29,    30,    31,    32,    33,
      34,    35,    36,    37,    38,    39,    40,    41,    42,    43,
      44,    45,    46,    47,    48,    49,    50,    51,    52,    -1,
      -1,    -1,    -1,    57,    -1,    59,     4,     5,     6,     7,
       8,     9,    10,    11,    12,    13,    14,    15,    16,    17,
      -1,    -1,    20,    -1,    22,    23,    24,    25,    26,    27,
      28,    29,    30,    31,    32,    33,    34,    35,    36,    37,
      38,    39,    40,    41,    42,    43,    44,    45,    46,    47,
      48,    49,    50,    51,    52,    -1,    -1,    -1,    -1,    57,
     114,    59,   116,   117,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,   114,    -1,   116,   117
};

/* YYSTOS[STATE-NUM] -- The symbol kind of the accessing symbol of
   state STATE-NUM.  */
static const yytype_int16 yystos[] =
{
       0,    79,   130,   145,   426,   427,   444,   445,   446,   169,
      13,    95,   114,   116,   117,   118,   119,   120,   121,   122,
     123,   124,   125,   201,   202,   204,   447,   448,   449,     0,
     444,   197,   446,   169,   447,   174,   175,   169,   197,     1,
       3,     4,     5,     6,     7,     8,     9,    10,    11,    12,
      13,    14,    15,    16,    17,    18,    20,    22,    23,    24,
      25,    26,    27,    28,    29,    30,    31,    32,    33,    34,
      35,    36,    37,    38,    39,    40,    41,    42,    43,    44,
      45,    46,    47,    48,    49,    50,    51,    52,    57,    59,
      64,    65,    66,    67,    68,    69,    70,    71,    72,    76,
      80,   108,   113,   114,   116,   117,   129,   143,   169,   170,
     172,   173,   180,   181,   192,   194,   202,   203,   217,   312,
     313,   314,   315,   316,   317,   318,   319,   320,   321,   322,
     323,   326,   329,   331,   332,   333,   334,   335,   336,   337,
     338,   339,   340,   342,   344,   345,   346,   348,   349,   353,
     354,   355,   356,   357,   359,   365,   366,   367,   368,   380,
     385,   418,   421,   432,   438,   440,   450,   455,   456,   457,
     458,   459,   460,   461,   462,   488,   506,   507,   508,   509,
     447,   171,   448,    55,    58,    60,    61,    63,    80,   110,
     111,   112,   114,   115,   126,   127,   128,   131,   132,   133,
     135,   136,   169,   173,   179,   182,   183,   184,   185,   192,
     200,   201,   205,   206,   207,   210,   215,   216,   217,   218,
     219,   222,   223,   224,   225,   226,   227,   228,   229,   230,
     231,   232,   233,   235,   236,   237,   238,   243,   355,   432,
     177,   249,   202,   444,   128,   169,    65,    68,    69,    71,
     169,   169,   383,   444,   341,   342,   204,   419,   420,   204,
     432,   169,   169,     4,   114,   116,   117,   333,   335,   338,
     339,   169,   217,   445,   450,   456,   457,   458,   460,   461,
     462,   116,   356,    64,   173,   174,   181,   217,   238,   318,
     319,   328,   330,   332,   336,   337,   344,   345,   351,   352,
     353,   354,   355,   358,   365,   366,   385,   392,   393,   394,
     395,   396,   397,   488,   501,   502,   503,   504,   509,   510,
     202,   173,   319,   329,   332,   345,   349,   354,   445,   455,
     459,   488,   505,   506,   509,   510,   194,   194,   199,   166,
     177,   193,   241,   401,    96,   175,   439,   108,   204,   443,
     175,   175,   175,   194,   116,   117,   169,   217,   324,   325,
     450,   451,   452,   453,   454,   455,   459,   463,   464,   465,
     466,   467,   468,   469,   470,   471,   477,     3,    53,    54,
      56,    62,   347,     3,   173,   217,   318,   319,   333,   337,
     339,   350,   355,   435,   455,   459,   509,   444,    76,   316,
     318,   332,   345,   349,   354,   436,   455,   459,    72,   338,
     444,   338,   333,   339,   444,   327,   338,   339,   347,   366,
     333,   338,   333,   444,   172,   444,   175,   198,   169,   249,
     444,   444,     3,   307,   308,   323,   326,   332,   336,   173,
     217,   329,   332,   507,   509,   204,   204,   171,   169,   215,
     169,   169,   215,   169,   169,   215,   219,   169,   114,   116,
     117,   333,   338,   339,   169,   215,   215,    19,    21,    92,
     173,   182,   183,   217,   220,   221,   238,   245,   249,   329,
     332,   368,   399,   505,   509,   170,   175,   238,   169,   207,
     202,   173,   178,   173,   178,   128,   132,   134,   135,   136,
     169,   172,   173,   177,   178,   147,   148,   149,   150,   151,
     152,   153,   154,   155,   156,   157,   193,   240,   241,   242,
     169,   215,   219,   219,   186,   181,   187,   188,   182,   183,
     137,   138,   139,   140,   189,   190,   141,   142,   180,   179,
     191,   143,   144,   192,   171,   175,   172,   198,   168,   197,
     193,   316,   318,   329,   332,   433,   434,    64,    72,    73,
      74,    75,   173,   191,   204,   407,   409,   413,   415,   416,
     355,   171,   173,   217,   328,   332,   345,   352,   354,   397,
     501,   509,   444,   116,   117,   184,   202,   355,   384,   477,
     169,   414,   415,   169,   205,   233,   234,   171,   173,   238,
     399,   400,   417,   445,   510,   332,   445,   456,   457,   458,
     460,   461,   462,   171,   171,   171,   171,   171,   171,   171,
     444,   174,   238,   332,   336,   116,   173,   202,   329,   332,
     488,   507,   174,   173,   330,   332,   345,   352,   354,   445,
     500,   501,   509,   510,   174,   169,   169,   173,   180,   193,
     217,   450,   472,   473,   474,   475,   476,   477,   478,   479,
     480,   488,   490,   491,   492,   493,   494,   495,   512,   146,
     173,   217,   358,   503,   509,   332,   352,   338,   333,   444,
     444,   174,   175,   174,   175,   330,   332,   502,   509,   204,
     173,   330,   488,   502,   509,   169,   204,   174,   173,   455,
     459,   509,   444,   329,   332,   455,   459,   173,   175,   114,
     172,   173,   177,   201,   203,   238,   402,   403,   404,   405,
     406,    22,   402,   169,   204,   249,   169,   169,   444,   444,
     202,   445,   450,   452,   453,   454,   463,   465,   466,   467,
     469,   470,   471,   332,   445,   451,   464,   468,   175,   443,
     173,   444,   485,   488,   443,   444,   444,   439,   307,   169,
     444,   485,   443,   444,   444,   439,   444,   444,   169,   217,
     332,   441,   450,   451,   455,   464,   468,   169,   169,   331,
     332,   445,   329,   173,   174,   329,   505,   510,   443,   444,
     357,   177,   439,   307,   204,   204,   401,   318,   337,   437,
     455,   459,   444,   177,   439,   307,   419,   444,   332,   345,
     444,   332,   332,   444,   116,   356,   116,   117,   202,   355,
     360,   419,   146,   202,   332,   389,   390,   394,   395,   398,
     445,   444,   249,   323,   194,   455,   468,   332,   181,   238,
     393,   445,   217,   509,   204,   443,   169,   443,   171,   399,
     445,   510,   207,   399,   173,   399,   400,   238,   399,   171,
     399,   399,   399,   174,   171,   182,   183,   221,    18,   334,
     171,   175,   171,   169,   217,   481,   482,   483,   484,   485,
     180,   181,   171,   175,   511,   174,   175,   177,   193,   238,
     202,   238,   202,   126,   173,   202,   235,   126,   173,   204,
     368,   170,   238,   244,   235,   202,   177,   238,   399,   510,
     219,   222,   222,   222,   223,   223,   224,   224,   225,   225,
     225,   225,   226,   226,   227,   228,   229,   230,   231,   176,
     245,   237,   173,   202,    77,   309,   310,   238,   441,   173,
     319,   430,   177,   169,   204,   177,   204,   146,   180,   181,
     412,   171,   175,   204,   416,   171,   174,   169,   180,   217,
     509,   171,   202,   384,   477,   444,   177,   444,   407,   193,
     407,   171,   171,   175,   171,   175,   399,   510,   171,   171,
     171,   171,   171,   171,   169,   444,   485,   488,   169,   485,
     488,   202,   169,   330,   488,   502,   509,   173,   181,   217,
     238,   355,   238,   332,   169,   169,   329,   507,   509,   330,
     332,   196,   169,   389,   450,   473,   474,   475,   478,   491,
     492,   493,   174,   196,    18,   238,   332,   444,   445,   472,
     476,   490,   169,   444,   494,   512,   444,   444,   512,   169,
     444,   494,   444,   444,   512,   444,   444,   488,   174,   234,
     174,   332,   330,   500,   510,   204,   332,   202,   393,   396,
     396,   397,   512,   330,   502,   509,   196,   512,   196,   173,
     203,   233,   234,   442,   403,   176,   175,   511,   402,   172,
     173,   193,   406,   417,   169,   205,   196,   202,   441,   193,
     450,   452,   453,   454,   463,   465,   466,   467,   469,   470,
     471,   171,   171,   171,   171,   171,   171,   171,   171,   171,
     171,   451,   464,   468,   451,   464,   468,   444,   193,   174,
     238,   339,   355,   486,   401,   249,   439,   389,   401,   249,
     445,   450,   332,   445,   441,   169,   245,   400,   245,   400,
     441,   116,   430,   249,   439,   177,   177,   439,   307,   430,
     249,   439,   444,   444,   444,   177,   171,   175,   171,   175,
     394,   395,   194,   174,   174,   175,   204,   443,   196,   171,
     399,   171,   175,   171,   175,   171,   175,   171,   219,   171,
     171,   171,   219,    18,   334,   238,   389,   482,   483,   484,
     332,   444,   445,   481,   444,   444,   171,   171,   170,   177,
     219,   244,   174,   174,   244,   235,   238,   174,   174,   126,
     131,   133,   180,   203,   211,   212,   213,   171,   211,   174,
     175,   168,   403,   171,   171,   233,   176,   211,   204,   311,
       1,   250,   251,   444,    77,   393,   432,   430,   204,   174,
       1,   316,   318,   330,   332,   422,   423,   424,   425,   169,
     411,   409,   410,    85,   343,    18,   332,   444,   177,   444,
     381,    10,   179,   384,   386,   387,   384,   171,   400,   171,
     194,   205,   238,   400,   169,   444,   485,   488,   169,   485,
     488,   389,   389,   146,   391,   392,   393,   330,   502,   509,
     174,   174,   174,   238,   196,   196,   391,   478,   171,   171,
     171,   171,   171,   171,   171,   171,     5,   332,   169,   444,
     450,   477,   472,   476,   490,   169,   180,   217,   472,   476,
     389,   389,   174,   512,   174,   175,   391,   204,   211,   146,
     174,   185,   174,   511,   402,   404,   168,   171,   196,   171,
     391,   238,   171,   171,   171,   171,   171,   171,   171,   171,
     171,   169,   444,   485,   488,   169,   444,   485,   488,   169,
     444,   485,   488,   441,    22,   488,   159,   175,   185,   487,
     174,   175,   249,   171,   450,   171,   171,   171,   171,   428,
     429,   444,   249,   168,   422,   430,   249,   439,   428,   249,
     362,   363,   361,   369,   146,   444,   202,   443,   391,   171,
     328,   202,    85,   208,   209,   399,   219,   219,   219,   171,
     171,   171,   171,   481,   481,   219,   219,   177,   403,   175,
     511,   511,   168,   214,   173,   212,   214,   203,   214,   174,
     175,   134,   172,   174,   170,   238,   511,   233,   174,   175,
     194,   168,   251,    18,    78,    80,    81,    83,    86,    87,
      88,    89,    90,    91,    92,    94,    95,    96,    97,   100,
     101,   102,   103,   104,   105,   106,   108,   116,   117,   129,
     169,   173,   204,   245,   246,   247,   248,   249,   253,   254,
     264,   271,   272,   273,   274,   275,   280,   281,   284,   285,
     286,   287,   288,   289,   290,   296,   297,   298,   312,   332,
     336,   440,   311,   431,   428,   171,   414,   441,   168,   423,
     175,   194,   175,   194,   417,   193,   408,   408,   382,   386,
     384,   384,   355,   175,   511,   204,   177,   177,   171,   389,
     389,   171,   171,   171,   175,   175,   174,   391,   391,   199,
     171,   169,   444,   485,   488,   169,   444,   494,   169,   444,
     494,   488,   331,     5,   181,   199,   238,   450,   444,   444,
     169,    18,   332,   445,   171,   171,   396,   199,   401,   174,
     234,   234,   168,   402,   444,   391,   444,   199,   169,   444,
     485,   488,   169,   444,   485,   488,   169,   444,   485,   488,
     389,   389,   389,   443,   174,   245,   238,   238,   339,   355,
     431,   444,   197,   168,   428,   249,   431,   177,   177,   177,
     168,   444,   394,   395,   199,   489,   490,   171,   176,   171,
     175,   176,   169,   444,   485,   488,   403,   511,   174,   174,
     132,   211,   214,   212,   173,   212,   173,   212,   168,   204,
     169,    68,    69,   194,   249,   312,   440,   169,   169,    18,
     247,   169,   169,   194,   204,   194,   204,   181,   204,   177,
     246,   169,    85,   194,   204,   169,   169,   247,   169,   249,
     238,   239,   239,    14,   299,   275,   286,   176,   194,    98,
      99,   279,   283,   120,   144,   278,   119,   143,   282,   278,
     398,   332,   194,   431,   204,   204,   441,   171,   400,   414,
     414,   384,   511,   177,   177,    10,   387,   168,   193,   388,
     386,   168,   422,   171,   171,   146,   393,   146,   199,   199,
     171,   389,   389,   389,   238,   238,   199,   174,   199,   171,
     174,   199,   171,   389,   389,   389,   171,   171,   171,   401,
     174,   487,   168,   197,   432,   431,   168,   369,   369,   369,
     169,   364,     3,     5,    10,    80,   313,   320,   321,   329,
     332,   370,   376,   505,   171,   171,   238,   209,   238,   389,
     511,   168,   174,   211,   211,   235,   194,   249,   194,   249,
     245,   256,   312,   314,   317,   323,   332,   336,   245,    87,
     171,   256,   158,   159,   162,   163,   170,   171,   194,   245,
     265,   266,   268,   312,   194,   194,   245,   194,   403,   194,
     245,   194,   194,   417,   245,   265,   121,   122,   123,   124,
     125,   291,   293,   294,   194,   107,   194,    91,   169,   171,
     444,   169,   169,   247,   247,   275,   169,   285,   275,   285,
     249,   168,   412,   177,   168,   386,   386,   355,   204,   444,
     177,   234,   511,   168,   171,   171,   171,   171,   171,   199,
     199,   174,   174,   171,   444,   171,   171,   171,   238,   432,
     198,   168,   168,   168,   168,   417,   444,   329,   444,   329,
     376,   194,   194,   194,   169,   176,   217,   371,   372,   373,
     379,   450,   451,   464,   468,   175,   194,   204,   444,   171,
     168,   174,   174,   171,   171,   245,   332,   171,   169,   247,
     171,   185,   194,   268,   269,   247,   246,   194,   269,   171,
     176,   245,   170,   245,   246,   268,   194,   511,   171,   171,
     171,   171,   249,   293,   294,   169,   238,   169,   205,     1,
     247,   219,   276,   245,    82,   118,   277,   279,    82,   408,
     386,   444,   511,   511,   388,   403,   168,   444,   444,   174,
     174,   198,   364,   364,   364,   171,   371,   329,   368,   377,
     505,   371,   194,   445,   450,   238,   332,   445,   168,   175,
     194,   378,   379,   378,   378,   204,   247,   247,    84,    85,
     177,   259,   260,   261,   171,   245,    82,   247,   245,   170,
     245,    82,   194,   170,   245,   246,   268,   332,   354,   170,
     245,   247,   266,   269,   160,   161,   164,   165,   269,   270,
     194,   245,   168,   177,   261,   247,   247,   169,   295,   330,
     332,   505,   194,   205,   171,   176,   171,   175,   176,   171,
     247,   169,   247,   247,   247,   414,   511,   168,   168,   511,
     444,   444,   444,   444,   194,   169,   217,   374,   375,   485,
     496,   497,   498,   499,   194,   175,   194,   194,   450,   444,
      82,    93,   255,     1,   234,   257,   258,   442,     1,   176,
       1,   197,   247,   259,    82,   194,   171,   247,    82,   194,
     185,   185,   247,   246,   269,   269,   270,   194,    64,   245,
     267,   355,   185,   185,    82,   170,   245,   170,   245,   245,
     246,   194,     1,   197,   295,   194,   292,   169,   217,   441,
     496,   202,   176,   194,   173,   205,   300,   301,   302,   219,
     235,   245,   278,   168,   444,   444,   168,   497,   498,   499,
     332,   444,   496,   175,   194,   444,   444,   373,   247,   169,
     146,     1,   175,   176,   168,   305,   306,   444,   247,    82,
     194,   247,   245,   170,   170,   245,   170,   245,   170,   245,
     245,   246,   202,   355,   170,   245,   170,   245,   247,   185,
     185,   185,   185,   168,   305,   292,   233,   171,   332,   445,
     176,   114,   169,   171,   176,   175,   171,   171,    82,   274,
     444,   171,   171,   171,   496,   444,   256,   234,   257,   260,
     262,   263,   312,   312,   247,   185,   185,   185,   185,   170,
     170,   245,   170,   245,   170,   245,   262,   171,   249,   300,
     174,   234,   194,   300,   302,   247,    82,   169,   444,   485,
     488,   375,   171,   252,   444,   168,   260,   170,   170,   245,
     170,   245,   170,   245,   168,   249,   176,   205,   171,   171,
     176,   247,   389,   247,     1,   444,   247,   252,   205,   303,
     169,   194,   303,   171,   255,   247,   175,   176,   234,   171,
     205,   204,   304,   171,   194,   171,   175,   194,   204
};

/* YYR1[RULE-NUM] -- Symbol kind of the left-hand side of rule RULE-NUM.  */
static const yytype_int16 yyr1[] =
{
       0,   195,   196,   197,   198,   199,   200,   200,   200,   200,
     200,   201,   201,   201,   201,   201,   201,   201,   201,   202,
     202,   203,   203,   204,   204,   204,   205,   206,   206,   207,
     207,   207,   207,   207,   207,   207,   207,   207,   207,   207,
     207,   207,   207,   207,   208,   208,   209,   209,   210,   210,
     210,   210,   210,   210,   210,   210,   210,   210,   210,   210,
     210,   210,   210,   210,   210,   210,   210,   210,   210,   210,
     210,   211,   211,   212,   212,   212,   212,   212,   212,   212,
     213,   213,   213,   213,   214,   214,   215,   215,   215,   215,
     215,   215,   215,   215,   215,   215,   215,   215,   215,   215,
     215,   215,   215,   215,   215,   216,   216,   217,   217,   217,
     218,   218,   218,   218,   219,   219,   219,   219,   219,   219,
     219,   219,   219,   220,   220,   220,   220,   221,   221,   222,
     222,   223,   223,   223,   223,   224,   224,   224,   225,   225,
     225,   226,   226,   226,   226,   226,   227,   227,   227,   228,
     228,   229,   229,   230,   230,   231,   231,   232,   232,   233,
     233,   233,   234,   235,   235,   236,   236,   237,   237,   237,
     238,   238,   238,   239,   239,   240,   240,   241,   241,   242,
     242,   242,   242,   242,   242,   242,   242,   242,   242,   242,
     243,   243,   243,   243,   243,   244,   244,   244,   244,   245,
     245,   246,   246,   247,   247,   247,   247,   247,   247,   247,
     247,   247,   247,   247,   247,   247,   247,   247,   247,   248,
     248,   249,   249,   250,   250,   251,   251,   251,   251,   251,
     251,   252,   252,   252,   253,   254,   254,   254,   254,   254,
     254,   254,   254,   255,   255,   255,   256,   256,   256,   256,
     257,   257,   257,   258,   258,   259,   259,   259,   259,   259,
     260,   260,   261,   262,   262,   263,   263,   264,   264,   264,
     264,   264,   264,   264,   264,   264,   264,   264,   264,   265,
     265,   266,   266,   266,   266,   266,   266,   266,   266,   266,
     266,   266,   266,   266,   266,   266,   266,   266,   266,   266,
     266,   266,   266,   266,   266,   266,   266,   266,   266,   266,
     266,   266,   266,   266,   266,   266,   266,   266,   266,   266,
     266,   266,   266,   266,   266,   266,   266,   266,   267,   267,
     267,   268,   268,   268,   268,   269,   269,   270,   270,   270,
     270,   271,   271,   271,   271,   271,   271,   271,   271,   271,
     271,   271,   271,   271,   271,   271,   271,   271,   271,   271,
     271,   272,   273,   274,   275,   275,   276,   276,   277,   278,
     278,   279,   279,   280,   280,   280,   280,   280,   280,   281,
     282,   282,   283,   284,   284,   285,   285,   286,   286,   286,
     287,   288,   289,   290,   290,   290,   291,   291,   292,   292,
     293,   293,   293,   293,   294,   295,   295,   295,   295,   295,
     296,   297,   297,   298,   298,   298,   298,   298,   299,   299,
     300,   300,   301,   301,   302,   302,   303,   303,   303,   304,
     304,   305,   305,   306,   306,   307,   307,   308,   308,   309,
     309,   310,   310,   311,   311,   312,   312,   312,   313,   313,
     314,   314,   314,   314,   314,   315,   315,   315,   316,   316,
     316,   316,   316,   316,   317,   317,   317,   317,   317,   318,
     318,   318,   318,   319,   319,   320,   320,   320,   321,   321,
     321,   321,   321,   322,   322,   323,   323,   323,   323,   324,
     324,   324,   324,   324,   325,   325,   326,   326,   326,   326,
     327,   327,   327,   328,   328,   328,   329,   329,   329,   330,
     330,   330,   331,   331,   332,   332,   333,   334,   334,   334,
     334,   334,   335,   336,   336,   336,   337,   337,   338,   338,
     338,   338,   338,   338,   338,   338,   338,   339,   340,   340,
     340,   340,   340,   340,   340,   340,   340,   340,   340,   340,
     340,   340,   340,   340,   340,   340,   340,   340,   340,   340,
     340,   340,   340,   340,   340,   340,   340,   340,   340,   340,
     340,   340,   341,   341,   342,   343,   343,   344,   344,   344,
     344,   344,   345,   345,   345,   346,   346,   346,   346,   347,
     347,   347,   347,   347,   347,   348,   348,   348,   348,   349,
     350,   349,   349,   351,   351,   351,   351,   352,   352,   352,
     353,   353,   353,   353,   354,   354,   354,   355,   355,   355,
     355,   355,   355,   356,   356,   356,   357,   357,   358,   358,
     360,   359,   361,   359,   362,   359,   363,   359,   359,   364,
     364,   365,   365,   366,   366,   367,   367,   367,   368,   368,
     368,   368,   368,   368,   368,   368,   369,   369,   370,   370,
     370,   370,   370,   370,   370,   370,   370,   370,   370,   370,
     371,   371,   372,   372,   373,   373,   373,   373,   374,   374,
     374,   375,   376,   376,   377,   377,   378,   378,   379,   380,
     380,   381,   380,   380,   382,   380,   380,   380,   383,   383,
     384,   384,   385,   385,   386,   386,   386,   386,   386,   387,
     387,   388,   388,   388,   389,   389,   389,   389,   390,   390,
     390,   390,   390,   390,   391,   391,   391,   391,   391,   391,
     391,   392,   392,   392,   392,   393,   393,   394,   394,   395,
     395,   396,   396,   396,   396,   396,   397,   397,   397,   397,
     397,   398,   398,   399,   399,   399,   400,   400,   400,   400,
     401,   401,   401,   401,   402,   402,   403,   403,   403,   403,
     403,   404,   404,   405,   405,   406,   406,   406,   406,   406,
     407,   407,   408,   408,   410,   409,   411,   409,   409,   409,
     409,   412,   412,   412,   412,   413,   413,   413,   413,   414,
     414,   415,   415,   416,   416,   417,   417,   417,   417,   418,
     418,   418,   419,   419,   420,   420,   421,   421,   421,   421,
     422,   422,   423,   423,   424,   424,   424,   425,   425,   425,
     426,   426,   427,   427,   428,   428,   429,   429,   430,   431,
     432,   432,   432,   432,   432,   432,   432,   432,   432,   432,
     432,   433,   432,   434,   432,   435,   432,   436,   432,   437,
     432,   432,   432,   432,   438,   438,   438,   439,   439,   440,
     440,   440,   440,   440,   440,   440,   440,   440,   440,   441,
     441,   441,   441,   442,   443,   443,   444,   444,   445,   445,
     446,   446,   446,   446,   447,   447,   448,   448,   448,   449,
     449,   449,   450,   450,   450,   451,   451,   451,   451,   452,
     452,   452,   452,   452,   453,   453,   453,   453,   453,   453,
     453,   454,   454,   454,   454,   455,   455,   455,   456,   456,
     456,   456,   456,   457,   457,   457,   457,   457,   458,   458,
     458,   458,   458,   458,   459,   459,   459,   460,   460,   460,
     460,   460,   461,   461,   461,   461,   461,   462,   462,   462,
     462,   462,   462,   463,   463,   464,   464,   464,   464,   465,
     465,   465,   465,   465,   466,   466,   466,   466,   466,   466,
     466,   467,   467,   467,   467,   468,   468,   468,   469,   469,
     469,   469,   469,   470,   470,   470,   470,   470,   471,   471,
     471,   471,   471,   471,   472,   472,   472,   472,   472,   473,
     473,   473,   473,   474,   474,   474,   474,   475,   475,   475,
     476,   476,   476,   476,   476,   477,   477,   478,   478,   478,
     478,   479,   479,   480,   480,   481,   481,   481,   482,   482,
     482,   482,   482,   482,   483,   483,   483,   483,   484,   484,
     484,   485,   485,   485,   485,   485,   485,   486,   486,   486,
     486,   486,   486,   487,   487,   488,   488,   488,   488,   489,
     489,   490,   490,   490,   490,   491,   491,   491,   491,   491,
     492,   492,   492,   492,   493,   493,   493,   494,   494,   494,
     495,   495,   495,   495,   495,   495,   496,   496,   496,   497,
     497,   497,   497,   497,   498,   498,   498,   498,   499,   499,
     500,   500,   500,   501,   501,   501,   502,   502,   502,   502,
     502,   502,   502,   503,   503,   503,   503,   503,   503,   503,
     503,   503,   503,   503,   503,   503,   503,   503,   504,   504,
     504,   504,   505,   505,   505,   506,   506,   507,   507,   507,
     507,   507,   507,   507,   508,   508,   508,   508,   508,   508,
     509,   509,   509,   510,   510,   510,   511,   511,   512,   512
};

/* YYR2[RULE-NUM] -- Number of symbols on the right-hand side of rule RULE-NUM.  */
static const yytype_int8 yyr2[] =
{
       0,     2,     0,     0,     0,     0,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     2,     1,
       1,     1,     1,     3,     3,     3,     5,     6,     2,     2,
       2,     2,     2,     2,     1,     3,     3,     3,     1,     4,
       4,     4,     4,     4,     7,     3,     3,     3,     3,     3,
       2,     5,     3,     3,     3,     5,     2,     2,     7,     8,
       5,     1,     3,     1,     2,     4,     3,     5,     3,     5,
       2,     2,     2,     3,     0,     2,     1,     1,     1,     2,
       2,     2,     2,     2,     2,     4,     5,     2,     4,     4,
       4,     6,     4,     2,     4,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     4,     5,     5,     4,     5,
       5,     5,     4,     2,     2,     3,     3,     1,     1,     1,
       3,     1,     3,     3,     3,     1,     3,     3,     1,     3,
       3,     1,     3,     3,     3,     3,     1,     3,     3,     1,
       3,     1,     3,     1,     3,     1,     3,     1,     3,     1,
       5,     4,     1,     0,     1,     1,     3,     1,     4,     1,
       1,     3,     6,     0,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       3,     4,     4,     6,     6,     1,     1,     3,     3,     1,
       3,     0,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     4,
       4,     2,     5,     1,     2,     2,     3,     2,     3,     2,
       1,     2,     3,     2,     2,     5,     6,     5,     9,     7,
       5,     9,     7,     5,     6,     2,     1,     1,     1,     2,
       1,     3,     1,     1,     3,     2,     3,     3,     2,     2,
       1,     2,     2,     0,     1,     2,     3,     4,     6,     5,
       7,     6,     7,     7,     8,     4,     6,     5,     7,     1,
       3,     4,     5,     4,     3,     5,     1,     2,     3,     3,
       3,     5,     5,     5,     5,     3,     5,     5,     5,     3,
       4,     5,     5,     5,     5,     5,     7,     7,     7,     7,
       7,     7,     7,     2,     3,     4,     4,     4,     4,     6,
       6,     6,     6,     6,     6,     6,     3,     4,     1,     2,
       2,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     3,     4,     2,     3,     3,     2,     3,     2,     3,
       3,     6,     2,     2,     3,     3,     3,     3,     3,     3,
       5,     5,     5,     4,     0,     1,     1,     3,     4,     1,
       1,     4,     6,     3,     5,     5,     5,     8,     9,     1,
       1,     1,     4,     3,     3,     1,     3,     1,     3,     5,
       1,     2,     5,     3,     3,     4,     6,     7,     0,     2,
       1,     1,     1,     1,     2,     1,     2,     2,     2,     1,
       3,     1,     1,     6,     8,    10,    12,    14,     0,     1,
       0,     1,     1,     3,     4,     7,     0,     1,     3,     1,
       3,     0,     1,     2,     2,     0,     1,     2,     3,     0,
       1,     3,     4,     1,     3,     2,     2,     2,     6,     4,
       1,     1,     1,     1,     1,     2,     3,     6,     3,     3,
       4,     5,     2,     3,     1,     2,     2,     3,     8,     9,
       9,     8,     8,     3,     5,     3,     3,     4,     4,     4,
       4,     3,     4,     4,     5,     2,     1,     1,     1,     3,
       3,     2,     4,     6,     1,     1,     1,     1,     1,     2,
       1,     1,     1,     1,     1,     1,     1,     1,     2,     1,
       1,     1,     0,     1,     2,     3,     1,     1,     1,     1,
       1,     1,     4,     1,     2,     3,     2,     3,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     0,     1,     5,     0,     1,     1,     2,     3,
       3,     3,     2,     3,     3,     1,     2,     2,     2,     4,
       4,     4,     4,     1,     1,     1,     2,     2,     3,     1,
       0,     3,     2,     1,     2,     2,     3,     1,     2,     2,
       2,     3,     3,     3,     1,     2,     2,     1,     2,     3,
       1,     2,     3,     1,     3,     4,     1,     1,     1,     1,
       0,     8,     0,    10,     0,    10,     0,    10,     1,     0,
       3,     3,     3,     1,     1,     2,     1,     1,     1,     2,
       1,     2,     1,     2,     1,     2,     0,     3,     3,     3,
       4,     4,     5,     4,     2,     2,     3,     4,     2,     2,
       0,     1,     1,     4,     1,     2,     2,     2,     0,     1,
       4,     1,     2,     3,     1,     2,     0,     1,     2,     8,
       9,     0,    11,    10,     0,    12,    11,     1,     2,     3,
       0,     1,     3,     3,     0,     3,     2,     5,     4,     1,
       1,     0,     2,     5,     0,     1,     1,     3,     1,     2,
       1,     2,     4,     4,     0,     1,     1,     1,     3,     3,
       3,     1,     3,     3,     5,     1,     3,     3,     3,     2,
       3,     1,     3,     3,     4,     1,     1,     1,     1,     2,
       1,     1,     3,     1,     2,     1,     1,     2,     1,     2,
       0,     2,     2,     4,     1,     4,     0,     1,     2,     3,
       4,     2,     2,     1,     2,     2,     3,     3,     5,     4,
       1,     3,     0,     2,     0,     5,     0,     5,     4,     1,
       8,     0,     1,     1,     1,     1,     1,     1,     1,     0,
       1,     1,     2,     5,     4,     1,     1,     3,     3,     2,
       3,     3,     2,     4,     1,     4,     7,     5,     8,     6,
       1,     2,     2,     2,     1,     1,     3,     2,     3,     1,
       0,     1,     4,     5,     0,     1,     4,     5,     0,     0,
       1,     1,     2,     2,     2,     2,     2,     2,     1,     2,
       5,     0,     6,     0,     8,     0,     7,     0,     7,     0,
       8,     1,     1,     2,     1,     2,     3,     0,     5,     3,
       4,     4,     4,     4,     5,     5,     5,     5,     6,     1,
       1,     1,     1,     3,     0,     5,     0,     1,     1,     2,
       6,     4,     3,     1,     1,     3,     0,     1,     4,     1,
       1,     1,     1,     2,     3,     2,     1,     2,     2,     2,
       3,     3,     4,     5,     2,     4,     5,     4,     5,     3,
       4,     6,     7,     3,     4,     2,     1,     2,     4,     6,
       7,     3,     4,     2,     3,     3,     4,     5,     4,     5,
       4,     5,     3,     4,     1,     1,     1,     4,     6,     7,
       3,     4,     2,     3,     3,     3,     4,     4,     5,     4,
       5,     3,     4,     1,     3,     2,     1,     2,     2,     2,
       3,     3,     4,     5,     2,     4,     5,     4,     5,     3,
       4,     6,     7,     3,     4,     2,     1,     2,     4,     6,
       7,     3,     4,     2,     3,     3,     4,     5,     4,     5,
       4,     5,     3,     4,     2,     4,     1,     2,     2,     2,
       3,     3,     4,     2,     4,     4,     3,     4,     6,     3,
       2,     4,     1,     2,     2,     1,     1,     2,     3,     3,
       4,     2,     4,     4,     6,     1,     2,     2,     2,     2,
       2,     3,     3,     4,     1,     4,     4,     3,     3,     6,
       3,     2,     3,     4,     5,     3,     1,     1,     1,     3,
       3,     3,     5,     1,     1,     3,     3,     4,     4,     0,
       1,     1,     3,     2,     2,     2,     2,     2,     3,     4,
       1,     4,     4,     3,     3,     6,     3,     1,     2,     1,
       2,     6,     5,     6,     7,     7,     1,     2,     2,     2,
       2,     2,     3,     4,     1,     4,     4,     3,     6,     3,
       1,     1,     2,     1,     1,     2,     2,     3,     3,     2,
       3,     2,     3,     3,     3,     2,     2,     4,     4,     3,
       3,     2,     2,     3,     2,     4,     3,     2,     4,     4,
       4,     5,     1,     2,     1,     1,     1,     2,     3,     3,
       2,     3,     2,     3,     3,     4,     2,     3,     4,     2,
       3,     4,     5,     5,     6,     6,     0,     1,     0,     2
};


enum { YYENOMEM = -2 };

#define yyerrok         (yyerrstatus = 0)
#define yyclearin       (yychar = YYEMPTY)

#define YYACCEPT        goto yyacceptlab
#define YYABORT         goto yyabortlab
#define YYERROR         goto yyerrorlab
#define YYNOMEM         goto yyexhaustedlab


#define YYRECOVERING()  (!!yyerrstatus)

#define YYBACKUP(Token, Value)                                    \
  do                                                              \
    if (yychar == YYEMPTY)                                        \
      {                                                           \
        yychar = (Token);                                         \
        yylval = (Value);                                         \
        YYPOPSTACK (yylen);                                       \
        yystate = *yyssp;                                         \
        goto yybackup;                                            \
      }                                                           \
    else                                                          \
      {                                                           \
        yyerror (YY_("syntax error: cannot back up")); \
        YYERROR;                                                  \
      }                                                           \
  while (0)

/* Backward compatibility with an undocumented macro.
   Use YYerror or YYUNDEF. */
#define YYERRCODE YYUNDEF

/* YYLLOC_DEFAULT -- Set CURRENT to span from RHS[1] to RHS[N].
   If N is 0, then set CURRENT to the empty location which ends
   the previous symbol: RHS[0] (always defined).  */

#ifndef YYLLOC_DEFAULT
# define YYLLOC_DEFAULT(Current, Rhs, N)                                \
    do                                                                  \
      if (N)                                                            \
        {                                                               \
          (Current).first_line   = YYRHSLOC (Rhs, 1).first_line;        \
          (Current).first_column = YYRHSLOC (Rhs, 1).first_column;      \
          (Current).last_line    = YYRHSLOC (Rhs, N).last_line;         \
          (Current).last_column  = YYRHSLOC (Rhs, N).last_column;       \
        }                                                               \
      else                                                              \
        {                                                               \
          (Current).first_line   = (Current).last_line   =              \
            YYRHSLOC (Rhs, 0).last_line;                                \
          (Current).first_column = (Current).last_column =              \
            YYRHSLOC (Rhs, 0).last_column;                              \
        }                                                               \
    while (0)
#endif

#define YYRHSLOC(Rhs, K) ((Rhs)[K])


/* Enable debugging if requested.  */
#if YYDEBUG

# ifndef YYFPRINTF
#  include <stdio.h> /* INFRINGES ON USER NAME SPACE */
#  define YYFPRINTF fprintf
# endif

# define YYDPRINTF(Args)                        \
do {                                            \
  if (yydebug)                                  \
    YYFPRINTF Args;                             \
} while (0)


/* YYLOCATION_PRINT -- Print the location on the stream.
   This macro was not mandated originally: define only if we know
   we won't break user code: when these are the locations we know.  */

# ifndef YYLOCATION_PRINT

#  if defined YY_LOCATION_PRINT

   /* Temporary convenience wrapper in case some people defined the
      undocumented and private YY_LOCATION_PRINT macros.  */
#   define YYLOCATION_PRINT(File, Loc)  YY_LOCATION_PRINT(File, *(Loc))

#  elif defined YYLTYPE_IS_TRIVIAL && YYLTYPE_IS_TRIVIAL

/* Print *YYLOCP on YYO.  Private, do not rely on its existence. */

YY_ATTRIBUTE_UNUSED
static int
yy_location_print_ (FILE *yyo, YYLTYPE const * const yylocp)
{
  int res = 0;
  int end_col = 0 != yylocp->last_column ? yylocp->last_column - 1 : 0;
  if (0 <= yylocp->first_line)
    {
      res += YYFPRINTF (yyo, "%d", yylocp->first_line);
      if (0 <= yylocp->first_column)
        res += YYFPRINTF (yyo, ".%d", yylocp->first_column);
    }
  if (0 <= yylocp->last_line)
    {
      if (yylocp->first_line < yylocp->last_line)
        {
          res += YYFPRINTF (yyo, "-%d", yylocp->last_line);
          if (0 <= end_col)
            res += YYFPRINTF (yyo, ".%d", end_col);
        }
      else if (0 <= end_col && yylocp->first_column < end_col)
        res += YYFPRINTF (yyo, "-%d", end_col);
    }
  return res;
}

#   define YYLOCATION_PRINT  yy_location_print_

    /* Temporary convenience wrapper in case some people defined the
       undocumented and private YY_LOCATION_PRINT macros.  */
#   define YY_LOCATION_PRINT(File, Loc)  YYLOCATION_PRINT(File, &(Loc))

#  else

#   define YYLOCATION_PRINT(File, Loc) ((void) 0)
    /* Temporary convenience wrapper in case some people defined the
       undocumented and private YY_LOCATION_PRINT macros.  */
#   define YY_LOCATION_PRINT  YYLOCATION_PRINT

#  endif
# endif /* !defined YYLOCATION_PRINT */


# define YY_SYMBOL_PRINT(Title, Kind, Value, Location)                    \
do {                                                                      \
  if (yydebug)                                                            \
    {                                                                     \
      YYFPRINTF (stderr, "%s ", Title);                                   \
      yy_symbol_print (stderr,                                            \
                  Kind, Value, Location); \
      YYFPRINTF (stderr, "\n");                                           \
    }                                                                     \
} while (0)


/*-----------------------------------.
| Print this symbol's value on YYO.  |
`-----------------------------------*/

static void
yy_symbol_value_print (FILE *yyo,
                       yysymbol_kind_t yykind, YYSTYPE const * const yyvaluep, YYLTYPE const * const yylocationp)
{
  FILE *yyoutput = yyo;
  YY_USE (yyoutput);
  YY_USE (yylocationp);
  if (!yyvaluep)
    return;
  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  YY_USE (yykind);
  YY_IGNORE_MAYBE_UNINITIALIZED_END
}


/*---------------------------.
| Print this symbol on YYO.  |
`---------------------------*/

static void
yy_symbol_print (FILE *yyo,
                 yysymbol_kind_t yykind, YYSTYPE const * const yyvaluep, YYLTYPE const * const yylocationp)
{
  YYFPRINTF (yyo, "%s %s (",
             yykind < YYNTOKENS ? "token" : "nterm", yysymbol_name (yykind));

  YYLOCATION_PRINT (yyo, yylocationp);
  YYFPRINTF (yyo, ": ");
  yy_symbol_value_print (yyo, yykind, yyvaluep, yylocationp);
  YYFPRINTF (yyo, ")");
}

/*------------------------------------------------------------------.
| yy_stack_print -- Print the state stack from its BOTTOM up to its |
| TOP (included).                                                   |
`------------------------------------------------------------------*/

static void
yy_stack_print (yy_state_t *yybottom, yy_state_t *yytop)
{
  YYFPRINTF (stderr, "Stack now");
  for (; yybottom <= yytop; yybottom++)
    {
      int yybot = *yybottom;
      YYFPRINTF (stderr, " %d", yybot);
    }
  YYFPRINTF (stderr, "\n");
}

# define YY_STACK_PRINT(Bottom, Top)                            \
do {                                                            \
  if (yydebug)                                                  \
    yy_stack_print ((Bottom), (Top));                           \
} while (0)


/*------------------------------------------------.
| Report that the YYRULE is going to be reduced.  |
`------------------------------------------------*/

static void
yy_reduce_print (yy_state_t *yyssp, YYSTYPE *yyvsp, YYLTYPE *yylsp,
                 int yyrule)
{
  int yylno = yyrline[yyrule];
  int yynrhs = yyr2[yyrule];
  int yyi;
  YYFPRINTF (stderr, "Reducing stack by rule %d (line %d):\n",
             yyrule - 1, yylno);
  /* The symbols being reduced.  */
  for (yyi = 0; yyi < yynrhs; yyi++)
    {
      YYFPRINTF (stderr, "   $%d = ", yyi + 1);
      yy_symbol_print (stderr,
                       YY_ACCESSING_SYMBOL (+yyssp[yyi + 1 - yynrhs]),
                       &yyvsp[(yyi + 1) - (yynrhs)],
                       &(yylsp[(yyi + 1) - (yynrhs)]));
      YYFPRINTF (stderr, "\n");
    }
}

# define YY_REDUCE_PRINT(Rule)          \
do {                                    \
  if (yydebug)                          \
    yy_reduce_print (yyssp, yyvsp, yylsp, Rule); \
} while (0)

/* Nonzero means print parse trace.  It is left uninitialized so that
   multiple parsers can coexist.  */
int yydebug;
#else /* !YYDEBUG */
# define YYDPRINTF(Args) ((void) 0)
# define YY_SYMBOL_PRINT(Title, Kind, Value, Location)
# define YY_STACK_PRINT(Bottom, Top)
# define YY_REDUCE_PRINT(Rule)
#endif /* !YYDEBUG */


/* YYINITDEPTH -- initial size of the parser's stacks.  */
#ifndef YYINITDEPTH
# define YYINITDEPTH 200
#endif

/* YYMAXDEPTH -- maximum size the stacks can grow to (effective only
   if the built-in stack extension method is used).

   Do not make this value too large; the results are undefined if
   YYSTACK_ALLOC_MAXIMUM < YYSTACK_BYTES (YYMAXDEPTH)
   evaluated with infinite-precision integer arithmetic.  */

#ifndef YYMAXDEPTH
# define YYMAXDEPTH 10000
#endif


/* Context of a parse error.  */
typedef struct
{
  yy_state_t *yyssp;
  yysymbol_kind_t yytoken;
  YYLTYPE *yylloc;
} yypcontext_t;

/* Put in YYARG at most YYARGN of the expected tokens given the
   current YYCTX, and return the number of tokens stored in YYARG.  If
   YYARG is null, return the number of expected tokens (guaranteed to
   be less than YYNTOKENS).  Return YYENOMEM on memory exhaustion.
   Return 0 if there are more than YYARGN expected tokens, yet fill
   YYARG up to YYARGN. */
static int
yypcontext_expected_tokens (const yypcontext_t *yyctx,
                            yysymbol_kind_t yyarg[], int yyargn)
{
  /* Actual size of YYARG. */
  int yycount = 0;
  int yyn = yypact[+*yyctx->yyssp];
  if (!yypact_value_is_default (yyn))
    {
      /* Start YYX at -YYN if negative to avoid negative indexes in
         YYCHECK.  In other words, skip the first -YYN actions for
         this state because they are default actions.  */
      int yyxbegin = yyn < 0 ? -yyn : 0;
      /* Stay within bounds of both yycheck and yytname.  */
      int yychecklim = YYLAST - yyn + 1;
      int yyxend = yychecklim < YYNTOKENS ? yychecklim : YYNTOKENS;
      int yyx;
      for (yyx = yyxbegin; yyx < yyxend; ++yyx)
        if (yycheck[yyx + yyn] == yyx && yyx != YYSYMBOL_YYerror
            && !yytable_value_is_error (yytable[yyx + yyn]))
          {
            if (!yyarg)
              ++yycount;
            else if (yycount == yyargn)
              return 0;
            else
              yyarg[yycount++] = YY_CAST (yysymbol_kind_t, yyx);
          }
    }
  if (yyarg && yycount == 0 && 0 < yyargn)
    yyarg[0] = YYSYMBOL_YYEMPTY;
  return yycount;
}




#ifndef yystrlen
# if defined __GLIBC__ && defined _STRING_H
#  define yystrlen(S) (YY_CAST (YYPTRDIFF_T, strlen (S)))
# else
/* Return the length of YYSTR.  */
static YYPTRDIFF_T
yystrlen (const char *yystr)
{
  YYPTRDIFF_T yylen;
  for (yylen = 0; yystr[yylen]; yylen++)
    continue;
  return yylen;
}
# endif
#endif

#ifndef yystpcpy
# if defined __GLIBC__ && defined _STRING_H && defined _GNU_SOURCE
#  define yystpcpy stpcpy
# else
/* Copy YYSRC to YYDEST, returning the address of the terminating '\0' in
   YYDEST.  */
static char *
yystpcpy (char *yydest, const char *yysrc)
{
  char *yyd = yydest;
  const char *yys = yysrc;

  while ((*yyd++ = *yys++) != '\0')
    continue;

  return yyd - 1;
}
# endif
#endif

#ifndef yytnamerr
/* Copy to YYRES the contents of YYSTR after stripping away unnecessary
   quotes and backslashes, so that it's suitable for yyerror.  The
   heuristic is that double-quoting is unnecessary unless the string
   contains an apostrophe, a comma, or backslash (other than
   backslash-backslash).  YYSTR is taken from yytname.  If YYRES is
   null, do not copy; instead, return the length of what the result
   would have been.  */
static YYPTRDIFF_T
yytnamerr (char *yyres, const char *yystr)
{
  if (*yystr == '"')
    {
      YYPTRDIFF_T yyn = 0;
      char const *yyp = yystr;
      for (;;)
        switch (*++yyp)
          {
          case '\'':
          case ',':
            goto do_not_strip_quotes;

          case '\\':
            if (*++yyp != '\\')
              goto do_not_strip_quotes;
            else
              goto append;

          append:
          default:
            if (yyres)
              yyres[yyn] = *yyp;
            yyn++;
            break;

          case '"':
            if (yyres)
              yyres[yyn] = '\0';
            return yyn;
          }
    do_not_strip_quotes: ;
    }

  if (yyres)
    return yystpcpy (yyres, yystr) - yyres;
  else
    return yystrlen (yystr);
}
#endif


static int
yy_syntax_error_arguments (const yypcontext_t *yyctx,
                           yysymbol_kind_t yyarg[], int yyargn)
{
  /* Actual size of YYARG. */
  int yycount = 0;
  /* There are many possibilities here to consider:
     - If this state is a consistent state with a default action, then
       the only way this function was invoked is if the default action
       is an error action.  In that case, don't check for expected
       tokens because there are none.
     - The only way there can be no lookahead present (in yychar) is if
       this state is a consistent state with a default action.  Thus,
       detecting the absence of a lookahead is sufficient to determine
       that there is no unexpected or expected token to report.  In that
       case, just report a simple "syntax error".
     - Don't assume there isn't a lookahead just because this state is a
       consistent state with a default action.  There might have been a
       previous inconsistent state, consistent state with a non-default
       action, or user semantic action that manipulated yychar.
     - Of course, the expected token list depends on states to have
       correct lookahead information, and it depends on the parser not
       to perform extra reductions after fetching a lookahead from the
       scanner and before detecting a syntax error.  Thus, state merging
       (from LALR or IELR) and default reductions corrupt the expected
       token list.  However, the list is correct for canonical LR with
       one exception: it will still contain any token that will not be
       accepted due to an error action in a later state.
  */
  if (yyctx->yytoken != YYSYMBOL_YYEMPTY)
    {
      int yyn;
      if (yyarg)
        yyarg[yycount] = yyctx->yytoken;
      ++yycount;
      yyn = yypcontext_expected_tokens (yyctx,
                                        yyarg ? yyarg + 1 : yyarg, yyargn - 1);
      if (yyn == YYENOMEM)
        return YYENOMEM;
      else
        yycount += yyn;
    }
  return yycount;
}

/* Copy into *YYMSG, which is of size *YYMSG_ALLOC, an error message
   about the unexpected token YYTOKEN for the state stack whose top is
   YYSSP.

   Return 0 if *YYMSG was successfully written.  Return -1 if *YYMSG is
   not large enough to hold the message.  In that case, also set
   *YYMSG_ALLOC to the required number of bytes.  Return YYENOMEM if the
   required number of bytes is too large to store.  */
static int
yysyntax_error (YYPTRDIFF_T *yymsg_alloc, char **yymsg,
                const yypcontext_t *yyctx)
{
  enum { YYARGS_MAX = 5 };
  /* Internationalized format string. */
  const char *yyformat = YY_NULLPTR;
  /* Arguments of yyformat: reported tokens (one for the "unexpected",
     one per "expected"). */
  yysymbol_kind_t yyarg[YYARGS_MAX];
  /* Cumulated lengths of YYARG.  */
  YYPTRDIFF_T yysize = 0;

  /* Actual size of YYARG. */
  int yycount = yy_syntax_error_arguments (yyctx, yyarg, YYARGS_MAX);
  if (yycount == YYENOMEM)
    return YYENOMEM;

  switch (yycount)
    {
#define YYCASE_(N, S)                       \
      case N:                               \
        yyformat = S;                       \
        break
    default: /* Avoid compiler warnings. */
      YYCASE_(0, YY_("syntax error"));
      YYCASE_(1, YY_("syntax error, unexpected %s"));
      YYCASE_(2, YY_("syntax error, unexpected %s, expecting %s"));
      YYCASE_(3, YY_("syntax error, unexpected %s, expecting %s or %s"));
      YYCASE_(4, YY_("syntax error, unexpected %s, expecting %s or %s or %s"));
      YYCASE_(5, YY_("syntax error, unexpected %s, expecting %s or %s or %s or %s"));
#undef YYCASE_
    }

  /* Compute error message size.  Don't count the "%s"s, but reserve
     room for the terminator.  */
  yysize = yystrlen (yyformat) - 2 * yycount + 1;
  {
    int yyi;
    for (yyi = 0; yyi < yycount; ++yyi)
      {
        YYPTRDIFF_T yysize1
          = yysize + yytnamerr (YY_NULLPTR, yytname[yyarg[yyi]]);
        if (yysize <= yysize1 && yysize1 <= YYSTACK_ALLOC_MAXIMUM)
          yysize = yysize1;
        else
          return YYENOMEM;
      }
  }

  if (*yymsg_alloc < yysize)
    {
      *yymsg_alloc = 2 * yysize;
      if (! (yysize <= *yymsg_alloc
             && *yymsg_alloc <= YYSTACK_ALLOC_MAXIMUM))
        *yymsg_alloc = YYSTACK_ALLOC_MAXIMUM;
      return -1;
    }

  /* Avoid sprintf, as that infringes on the user's name space.
     Don't have undefined behavior even if the translation
     produced a string with the wrong number of "%s"s.  */
  {
    char *yyp = *yymsg;
    int yyi = 0;
    while ((*yyp = *yyformat) != '\0')
      if (*yyp == '%' && yyformat[1] == 's' && yyi < yycount)
        {
          yyp += yytnamerr (yyp, yytname[yyarg[yyi++]]);
          yyformat += 2;
        }
      else
        {
          ++yyp;
          ++yyformat;
        }
  }
  return 0;
}


/*-----------------------------------------------.
| Release the memory associated to this symbol.  |
`-----------------------------------------------*/

static void
yydestruct (const char *yymsg,
            yysymbol_kind_t yykind, YYSTYPE *yyvaluep, YYLTYPE *yylocationp)
{
  YY_USE (yyvaluep);
  YY_USE (yylocationp);
  if (!yymsg)
    yymsg = "Deleting";
  YY_SYMBOL_PRINT (yymsg, yykind, yyvaluep, yylocationp);

  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  YY_USE (yykind);
  YY_IGNORE_MAYBE_UNINITIALIZED_END
}


/* Lookahead token kind.  */
int yychar;

/* The semantic value of the lookahead symbol.  */
YYSTYPE yylval;
/* Location data for the lookahead symbol.  */
YYLTYPE yylloc
# if defined YYLTYPE_IS_TRIVIAL && YYLTYPE_IS_TRIVIAL
  = { 1, 1, 1, 1 }
# endif
;
/* Number of syntax errors so far.  */
int yynerrs;




/*----------.
| yyparse.  |
`----------*/

int
yyparse (void)
{
    yy_state_fast_t yystate = 0;
    /* Number of tokens to shift before error messages enabled.  */
    int yyerrstatus = 0;

    /* Refer to the stacks through separate pointers, to allow yyoverflow
       to reallocate them elsewhere.  */

    /* Their size.  */
    YYPTRDIFF_T yystacksize = YYINITDEPTH;

    /* The state stack: array, bottom, top.  */
    yy_state_t yyssa[YYINITDEPTH];
    yy_state_t *yyss = yyssa;
    yy_state_t *yyssp = yyss;

    /* The semantic value stack: array, bottom, top.  */
    YYSTYPE yyvsa[YYINITDEPTH];
    YYSTYPE *yyvs = yyvsa;
    YYSTYPE *yyvsp = yyvs;

    /* The location stack: array, bottom, top.  */
    YYLTYPE yylsa[YYINITDEPTH];
    YYLTYPE *yyls = yylsa;
    YYLTYPE *yylsp = yyls;

  int yyn;
  /* The return value of yyparse.  */
  int yyresult;
  /* Lookahead symbol kind.  */
  yysymbol_kind_t yytoken = YYSYMBOL_YYEMPTY;
  /* The variables used to return semantic value and location from the
     action routines.  */
  YYSTYPE yyval;
  YYLTYPE yyloc;

  /* The locations where the error started and ended.  */
  YYLTYPE yyerror_range[3];

  /* Buffer for error messages, and its allocated size.  */
  char yymsgbuf[128];
  char *yymsg = yymsgbuf;
  YYPTRDIFF_T yymsg_alloc = sizeof yymsgbuf;

#define YYPOPSTACK(N)   (yyvsp -= (N), yyssp -= (N), yylsp -= (N))

  /* The number of symbols on the RHS of the reduced rule.
     Keep to zero when no symbol should be popped.  */
  int yylen = 0;

  YYDPRINTF ((stderr, "Starting parse\n"));

  yychar = YYEMPTY; /* Cause a token to be read.  */

  yylsp[0] = yylloc;
  goto yysetstate;


/*------------------------------------------------------------.
| yynewstate -- push a new state, which is found in yystate.  |
`------------------------------------------------------------*/
yynewstate:
  /* In all cases, when you get here, the value and location stacks
     have just been pushed.  So pushing a state here evens the stacks.  */
  yyssp++;


/*--------------------------------------------------------------------.
| yysetstate -- set current state (the top of the stack) to yystate.  |
`--------------------------------------------------------------------*/
yysetstate:
  YYDPRINTF ((stderr, "Entering state %d\n", yystate));
  YY_ASSERT (0 <= yystate && yystate < YYNSTATES);
  YY_IGNORE_USELESS_CAST_BEGIN
  *yyssp = YY_CAST (yy_state_t, yystate);
  YY_IGNORE_USELESS_CAST_END
  YY_STACK_PRINT (yyss, yyssp);

  if (yyss + yystacksize - 1 <= yyssp)
#if !defined yyoverflow && !defined YYSTACK_RELOCATE
    YYNOMEM;
#else
    {
      /* Get the current used size of the three stacks, in elements.  */
      YYPTRDIFF_T yysize = yyssp - yyss + 1;

# if defined yyoverflow
      {
        /* Give user a chance to reallocate the stack.  Use copies of
           these so that the &'s don't force the real ones into
           memory.  */
        yy_state_t *yyss1 = yyss;
        YYSTYPE *yyvs1 = yyvs;
        YYLTYPE *yyls1 = yyls;

        /* Each stack pointer address is followed by the size of the
           data in use in that stack, in bytes.  This used to be a
           conditional around just the two extra args, but that might
           be undefined if yyoverflow is a macro.  */
        yyoverflow (YY_("memory exhausted"),
                    &yyss1, yysize * YYSIZEOF (*yyssp),
                    &yyvs1, yysize * YYSIZEOF (*yyvsp),
                    &yyls1, yysize * YYSIZEOF (*yylsp),
                    &yystacksize);
        yyss = yyss1;
        yyvs = yyvs1;
        yyls = yyls1;
      }
# else /* defined YYSTACK_RELOCATE */
      /* Extend the stack our own way.  */
      if (YYMAXDEPTH <= yystacksize)
        YYNOMEM;
      yystacksize *= 2;
      if (YYMAXDEPTH < yystacksize)
        yystacksize = YYMAXDEPTH;

      {
        yy_state_t *yyss1 = yyss;
        union yyalloc *yyptr =
          YY_CAST (union yyalloc *,
                   YYSTACK_ALLOC (YY_CAST (YYSIZE_T, YYSTACK_BYTES (yystacksize))));
        if (! yyptr)
          YYNOMEM;
        YYSTACK_RELOCATE (yyss_alloc, yyss);
        YYSTACK_RELOCATE (yyvs_alloc, yyvs);
        YYSTACK_RELOCATE (yyls_alloc, yyls);
#  undef YYSTACK_RELOCATE
        if (yyss1 != yyssa)
          YYSTACK_FREE (yyss1);
      }
# endif

      yyssp = yyss + yysize - 1;
      yyvsp = yyvs + yysize - 1;
      yylsp = yyls + yysize - 1;

      YY_IGNORE_USELESS_CAST_BEGIN
      YYDPRINTF ((stderr, "Stack size increased to %ld\n",
                  YY_CAST (long, yystacksize)));
      YY_IGNORE_USELESS_CAST_END

      if (yyss + yystacksize - 1 <= yyssp)
        YYABORT;
    }
#endif /* !defined yyoverflow && !defined YYSTACK_RELOCATE */


  if (yystate == YYFINAL)
    YYACCEPT;

  goto yybackup;


/*-----------.
| yybackup.  |
`-----------*/
yybackup:
  /* Do appropriate processing given the current state.  Read a
     lookahead token if we need one and don't already have one.  */

  /* First try to decide what to do without reference to lookahead token.  */
  yyn = yypact[yystate];
  if (yypact_value_is_default (yyn))
    goto yydefault;

  /* Not known => get a lookahead token if don't already have one.  */

  /* YYCHAR is either empty, or end-of-input, or a valid lookahead.  */
  if (yychar == YYEMPTY)
    {
      YYDPRINTF ((stderr, "Reading a token\n"));
      yychar = yylex ();
    }

  if (yychar <= YYEOF)
    {
      yychar = YYEOF;
      yytoken = YYSYMBOL_YYEOF;
      YYDPRINTF ((stderr, "Now at end of input.\n"));
    }
  else if (yychar == YYerror)
    {
      /* The scanner already issued an error message, process directly
         to error recovery.  But do not keep the error token as
         lookahead, it is too special and may lead us to an endless
         loop in error recovery. */
      yychar = YYUNDEF;
      yytoken = YYSYMBOL_YYerror;
      yyerror_range[1] = yylloc;
      goto yyerrlab1;
    }
  else
    {
      yytoken = YYTRANSLATE (yychar);
      YY_SYMBOL_PRINT ("Next token is", yytoken, &yylval, &yylloc);
    }

  /* If the proper action on seeing token YYTOKEN is to reduce or to
     detect an error, take that action.  */
  yyn += yytoken;
  if (yyn < 0 || YYLAST < yyn || yycheck[yyn] != yytoken)
    goto yydefault;
  yyn = yytable[yyn];
  if (yyn <= 0)
    {
      if (yytable_value_is_error (yyn))
        goto yyerrlab;
      yyn = -yyn;
      goto yyreduce;
    }

  /* Count tokens shifted since error; after three, turn off error
     status.  */
  if (yyerrstatus)
    yyerrstatus--;

  /* Shift the lookahead token.  */
  YY_SYMBOL_PRINT ("Shifting", yytoken, &yylval, &yylloc);
  yystate = yyn;
  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  *++yyvsp = yylval;
  YY_IGNORE_MAYBE_UNINITIALIZED_END
  *++yylsp = yylloc;

  /* Discard the shifted token.  */
  yychar = YYEMPTY;
  goto yynewstate;


/*-----------------------------------------------------------.
| yydefault -- do the default action for the current state.  |
`-----------------------------------------------------------*/
yydefault:
  yyn = yydefact[yystate];
  if (yyn == 0)
    goto yyerrlab;
  goto yyreduce;


/*-----------------------------.
| yyreduce -- do a reduction.  |
`-----------------------------*/
yyreduce:
  /* yyn is the number of a rule to reduce with.  */
  yylen = yyr2[yyn];

  /* If YYLEN is nonzero, implement the default value of the action:
     '$$ = $1'.

     Otherwise, the following line sets YYVAL to garbage.
     This behavior is undocumented and Bison
     users should not rely upon it.  Assigning to YYVAL
     unconditionally makes the parser a bit smaller, and it avoids a
     GCC warning that YYVAL may be used uninitialized.  */
  yyval = yyvsp[1-yylen];

  /* Default location. */
  YYLLOC_DEFAULT (yyloc, (yylsp - yylen), yylen);
  yyerror_range[1] = yyloc;
  YY_REDUCE_PRINT (yyn);
  switch (yyn)
    {
  case 2: /* push: %empty  */
#line 752 "Parser/parser.yy"
                { typedefTable.enterScope(); }
#line 10713 "Parser/parser.cc"
    break;

  case 3: /* recovery_push: %empty  */
#line 758 "Parser/parser.yy"
                { enterRecoveryScope(); }
#line 10719 "Parser/parser.cc"
    break;

  case 4: /* recovery_pop: %empty  */
#line 762 "Parser/parser.yy"
                { leaveRecoveryScope(); }
#line 10725 "Parser/parser.cc"
    break;

  case 5: /* pop: %empty  */
#line 766 "Parser/parser.yy"
                { typedefTable.leaveScope(); }
#line 10731 "Parser/parser.cc"
    break;

  case 6: /* constant: INTEGERconstant  */
#line 773 "Parser/parser.yy"
                                                                                { (yyval.expr) = new ExpressionNode( build_constantInteger( (yyloc), *(yyvsp[0].tok) ) ); }
#line 10737 "Parser/parser.cc"
    break;

  case 7: /* constant: FLOATING_DECIMALconstant  */
#line 774 "Parser/parser.yy"
                                                                        { (yyval.expr) = new ExpressionNode( build_constantFloat( (yyloc), *(yyvsp[0].tok) ) ); }
#line 10743 "Parser/parser.cc"
    break;

  case 8: /* constant: FLOATING_FRACTIONconstant  */
#line 775 "Parser/parser.yy"
                                                                        { (yyval.expr) = new ExpressionNode( build_constantFloat( (yyloc), *(yyvsp[0].tok) ) ); }
#line 10749 "Parser/parser.cc"
    break;

  case 9: /* constant: FLOATINGconstant  */
#line 776 "Parser/parser.yy"
                                                                                { (yyval.expr) = new ExpressionNode( build_constantFloat( (yyloc), *(yyvsp[0].tok) ) ); }
#line 10755 "Parser/parser.cc"
    break;

  case 10: /* constant: CHARACTERconstant  */
#line 777 "Parser/parser.yy"
                                                                                { (yyval.expr) = new ExpressionNode( build_constantChar( (yyloc), *(yyvsp[0].tok) ) ); }
#line 10761 "Parser/parser.cc"
    break;

  case 22: /* identifier_at: '@'  */
#line 799 "Parser/parser.yy"
                { Token tok = { new string( DeclarationNode::anonymous.newName() ), yylval.tok.loc }; (yyval.tok) = tok; }
#line 10767 "Parser/parser.cc"
    break;

  case 26: /* string_literal: string_literal_list  */
#line 809 "Parser/parser.yy"
                                                                                { (yyval.expr) = new ExpressionNode( build_constantStr( (yyloc), *(yyvsp[0].str) ) ); }
#line 10773 "Parser/parser.cc"
    break;

  case 27: /* string_literal_list: STRINGliteral  */
#line 813 "Parser/parser.yy"
                                                                                { (yyval.str) = (yyvsp[0].tok); }
#line 10779 "Parser/parser.cc"
    break;

  case 28: /* string_literal_list: string_literal_list STRINGliteral  */
#line 815 "Parser/parser.yy"
                {
			if ( ! appendStr( *(yyvsp[-1].str), *(yyvsp[0].tok) ) ) YYERROR;		// append 2nd juxtaposed string to 1st
			delete (yyvsp[0].tok);									// allocated by lexer
			(yyval.str) = (yyvsp[-1].str);									// conversion from tok to str
		}
#line 10789 "Parser/parser.cc"
    break;

  case 29: /* primary_expression: IDENTIFIER  */
#line 826 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( build_varref( (yyloc), (yyvsp[0].tok) ) ); }
#line 10795 "Parser/parser.cc"
    break;

  case 30: /* primary_expression: quasi_keyword  */
#line 828 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( build_varref( (yyloc), (yyvsp[0].tok) ) ); }
#line 10801 "Parser/parser.cc"
    break;

  case 31: /* primary_expression: TYPEDIMname  */
#line 830 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( build_dimensionref( (yyloc), (yyvsp[0].tok) ) ); }
#line 10807 "Parser/parser.cc"
    break;

  case 33: /* primary_expression: '(' comma_expression ')'  */
#line 833 "Parser/parser.yy"
                { (yyval.expr) = (yyvsp[-1].expr); }
#line 10813 "Parser/parser.cc"
    break;

  case 34: /* primary_expression: '(' compound_statement ')'  */
#line 835 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( new ast::StmtExpr( (yyloc), dynamic_cast<ast::CompoundStmt *>( maybeMoveBuild( (yyvsp[-1].stmt) ) ) ) ); }
#line 10819 "Parser/parser.cc"
    break;

  case 35: /* primary_expression: type_name '.' identifier  */
#line 837 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( build_qualified_expr( (yyloc), DeclarationNode::newFromTypeData( (yyvsp[-2].type) ), build_varref( (yylsp[0]), (yyvsp[0].tok) ) ) ); }
#line 10825 "Parser/parser.cc"
    break;

  case 36: /* primary_expression: type_name '.' '[' field_name_list ']'  */
#line 839 "Parser/parser.yy"
                { SemanticError( (yyloc), "Qualified name is currently unimplemented." ); (yyval.expr) = nullptr; }
#line 10831 "Parser/parser.cc"
    break;

  case 37: /* primary_expression: GENERIC '(' assignment_expression ',' generic_assoc_list ')'  */
#line 841 "Parser/parser.yy"
                {
			// add the missing control expression to the GenericExpr and return it
			(yyvsp[-1].genexpr)->control = maybeMoveBuild( (yyvsp[-3].expr) );
			(yyval.expr) = new ExpressionNode( (yyvsp[-1].genexpr) );
		}
#line 10841 "Parser/parser.cc"
    break;

  case 38: /* primary_expression: IDENTIFIER IDENTIFIER  */
#line 851 "Parser/parser.yy"
                { IdentifierBeforeIdentifier( *(yyvsp[-1].tok).str, *(yyvsp[0].tok).str, "expression" ); YYERROR; }
#line 10847 "Parser/parser.cc"
    break;

  case 39: /* primary_expression: IDENTIFIER type_qualifier  */
#line 853 "Parser/parser.yy"
                { IdentifierBeforeType( *(yyvsp[-1].tok).str, "type qualifier" ); YYERROR; }
#line 10853 "Parser/parser.cc"
    break;

  case 40: /* primary_expression: IDENTIFIER storage_class  */
#line 855 "Parser/parser.yy"
                { IdentifierBeforeType( *(yyvsp[-1].tok).str, "storage class" ); YYERROR; }
#line 10859 "Parser/parser.cc"
    break;

  case 41: /* primary_expression: IDENTIFIER basic_type_name  */
#line 857 "Parser/parser.yy"
                { IdentifierBeforeType( *(yyvsp[-1].tok).str, "type" ); YYERROR; }
#line 10865 "Parser/parser.cc"
    break;

  case 42: /* primary_expression: IDENTIFIER TYPEDEFname  */
#line 859 "Parser/parser.yy"
                { IdentifierBeforeType( *(yyvsp[-1].tok).str, "type" ); YYERROR; }
#line 10871 "Parser/parser.cc"
    break;

  case 43: /* primary_expression: IDENTIFIER TYPEGENname  */
#line 861 "Parser/parser.yy"
                { IdentifierBeforeType( *(yyvsp[-1].tok).str, "type" ); YYERROR; }
#line 10877 "Parser/parser.cc"
    break;

  case 45: /* generic_assoc_list: generic_assoc_list ',' generic_association  */
#line 867 "Parser/parser.yy"
                {
			// steal the association node from the singleton and delete the wrapper
			assert( 1 == (yyvsp[0].genexpr)->associations.size() );
			(yyvsp[-2].genexpr)->associations.push_back( (yyvsp[0].genexpr)->associations.front() );
			delete (yyvsp[0].genexpr);
			(yyval.genexpr) = (yyvsp[-2].genexpr);
		}
#line 10889 "Parser/parser.cc"
    break;

  case 46: /* generic_association: type_no_function ':' assignment_expression  */
#line 878 "Parser/parser.yy"
                {
			// create a GenericExpr wrapper with one association pair
			(yyval.genexpr) = new ast::GenericExpr( (yyloc), nullptr, { { maybeMoveBuildType( (yyvsp[-2].decl) ), maybeMoveBuild( (yyvsp[0].expr) ) } } );
		}
#line 10898 "Parser/parser.cc"
    break;

  case 47: /* generic_association: DEFAULT ':' assignment_expression  */
#line 883 "Parser/parser.yy"
                { (yyval.genexpr) = new ast::GenericExpr( (yyloc), nullptr, { { maybeMoveBuild( (yyvsp[0].expr) ) } } ); }
#line 10904 "Parser/parser.cc"
    break;

  case 49: /* postfix_expression: postfix_expression '[' tuple_expression_list ']'  */
#line 892 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( build_binary_val( (yyloc), OperKinds::Index, (yyvsp[-3].expr), new ExpressionNode( build_tuple( (yyloc), (yyvsp[-1].expr) ) ) ) ); }
#line 10910 "Parser/parser.cc"
    break;

  case 50: /* postfix_expression: constant '[' assignment_expression ']'  */
#line 894 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( build_binary_val( (yyloc), OperKinds::Index, (yyvsp[-3].expr), (yyvsp[-1].expr) ) ); }
#line 10916 "Parser/parser.cc"
    break;

  case 51: /* postfix_expression: string_literal '[' assignment_expression ']'  */
#line 896 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( build_binary_val( (yyloc), OperKinds::Index, (yyvsp[-3].expr), (yyvsp[-1].expr) ) ); }
#line 10922 "Parser/parser.cc"
    break;

  case 52: /* postfix_expression: postfix_expression '{' argument_expression_list_opt '}'  */
#line 898 "Parser/parser.yy"
                {
			Token fn;
			fn.str = new std::string( "?{}" );			// location undefined - use location of '{'?
			(yyval.expr) = new ExpressionNode( new ast::ConstructorExpr( (yyloc), build_func( (yyloc), new ExpressionNode( build_varref( (yyloc), fn ) ), (yyvsp[-3].expr)->set_last( (yyvsp[-1].expr) ) ) ) );
		}
#line 10932 "Parser/parser.cc"
    break;

  case 53: /* postfix_expression: postfix_expression '(' argument_expression_list_opt ')'  */
#line 904 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( build_func( (yyloc), (yyvsp[-3].expr), (yyvsp[-1].expr) ) ); }
#line 10938 "Parser/parser.cc"
    break;

  case 54: /* postfix_expression: VA_ARG '(' primary_expression ',' declaration_specifier_nobody abstract_parameter_declarator_opt ')'  */
#line 906 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( build_va_arg( (yyloc), (yyvsp[-4].expr), ( (yyvsp[-1].decl) ? (yyvsp[-1].decl)->addType( (yyvsp[-2].decl) ) : (yyvsp[-2].decl) ) ) ); }
#line 10944 "Parser/parser.cc"
    break;

  case 55: /* postfix_expression: postfix_expression '`' identifier  */
#line 908 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( build_func( (yyloc), new ExpressionNode( build_varref( (yylsp[0]), build_postfix_name( (yyvsp[0].tok) ) ) ), (yyvsp[-2].expr) ) ); }
#line 10950 "Parser/parser.cc"
    break;

  case 56: /* postfix_expression: constant '`' identifier  */
#line 910 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( build_func( (yyloc), new ExpressionNode( build_varref( (yylsp[0]), build_postfix_name( (yyvsp[0].tok) ) ) ), (yyvsp[-2].expr) ) ); }
#line 10956 "Parser/parser.cc"
    break;

  case 57: /* postfix_expression: string_literal '`' identifier  */
#line 912 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( build_func( (yyloc), new ExpressionNode( build_varref( (yylsp[0]), build_postfix_name( (yyvsp[0].tok) ) ) ), (yyvsp[-2].expr) ) ); }
#line 10962 "Parser/parser.cc"
    break;

  case 58: /* postfix_expression: postfix_expression '.' identifier_or_type_name  */
#line 932 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( build_fieldSel( (yylsp[0]), (yyvsp[-2].expr), build_varref( (yylsp[0]), (yyvsp[0].tok) ) ) ); }
#line 10968 "Parser/parser.cc"
    break;

  case 59: /* postfix_expression: postfix_expression '.' INTEGERconstant  */
#line 935 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( build_fieldSel( (yyloc), (yyvsp[-2].expr), build_constantInteger( (yyloc), *(yyvsp[0].tok) ) ) ); }
#line 10974 "Parser/parser.cc"
    break;

  case 60: /* postfix_expression: postfix_expression FLOATING_FRACTIONconstant  */
#line 937 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( build_fieldSel( (yyloc), (yyvsp[-1].expr), build_field_name_FLOATING_FRACTIONconstant( (yyloc), *(yyvsp[0].tok) ) ) ); }
#line 10980 "Parser/parser.cc"
    break;

  case 61: /* postfix_expression: postfix_expression '.' '[' field_name_list ']'  */
#line 939 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( build_fieldSel( (yyloc), (yyvsp[-4].expr), build_tuple( (yyloc), (yyvsp[-1].expr) ) ) ); }
#line 10986 "Parser/parser.cc"
    break;

  case 62: /* postfix_expression: postfix_expression '.' aggregate_control  */
#line 941 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( build_keyword_cast( (yyloc), (yyvsp[0].aggKey), (yyvsp[-2].expr) ) ); }
#line 10992 "Parser/parser.cc"
    break;

  case 63: /* postfix_expression: postfix_expression ARROW identifier  */
#line 943 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( build_pfieldSel( (yylsp[0]), (yyvsp[-2].expr), build_varref( (yylsp[0]), (yyvsp[0].tok) ) ) ); }
#line 10998 "Parser/parser.cc"
    break;

  case 64: /* postfix_expression: postfix_expression ARROW INTEGERconstant  */
#line 945 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( build_pfieldSel( (yyloc), (yyvsp[-2].expr), build_constantInteger( (yyloc), *(yyvsp[0].tok) ) ) ); }
#line 11004 "Parser/parser.cc"
    break;

  case 65: /* postfix_expression: postfix_expression ARROW '[' field_name_list ']'  */
#line 947 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( build_pfieldSel( (yyloc), (yyvsp[-4].expr), build_tuple( (yyloc), (yyvsp[-1].expr) ) ) ); }
#line 11010 "Parser/parser.cc"
    break;

  case 66: /* postfix_expression: postfix_expression ICR  */
#line 949 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( build_unary_val( (yyloc), OperKinds::IncrPost, (yyvsp[-1].expr) ) ); }
#line 11016 "Parser/parser.cc"
    break;

  case 67: /* postfix_expression: postfix_expression DECR  */
#line 951 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( build_unary_val( (yyloc), OperKinds::DecrPost, (yyvsp[-1].expr) ) ); }
#line 11022 "Parser/parser.cc"
    break;

  case 68: /* postfix_expression: '(' type_no_function ')' '{' initializer_list_opt comma_opt '}'  */
#line 953 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( build_compoundLiteral( (yyloc), (yyvsp[-5].decl), new InitializerNode( (yyvsp[-2].init), true ) ) ); }
#line 11028 "Parser/parser.cc"
    break;

  case 69: /* postfix_expression: '(' type_no_function ')' '@' '{' initializer_list_opt comma_opt '}'  */
#line 955 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( build_compoundLiteral( (yyloc), (yyvsp[-6].decl), (new InitializerNode( (yyvsp[-2].init), true ))->set_maybeConstructed( false ) ) ); }
#line 11034 "Parser/parser.cc"
    break;

  case 70: /* postfix_expression: '^' primary_expression '{' argument_expression_list_opt '}'  */
#line 957 "Parser/parser.yy"
                {
			Token fn;
			fn.str = new string( "^?{}" );				// location undefined
			(yyval.expr) = new ExpressionNode( build_func( (yyloc), new ExpressionNode( build_varref( (yyloc), fn ) ), (yyvsp[-3].expr)->set_last( (yyvsp[-1].expr) ) ) );
		}
#line 11044 "Parser/parser.cc"
    break;

  case 72: /* field_name_list: field_name_list ',' field  */
#line 966 "Parser/parser.yy"
                                                                        { (yyval.expr) = (yyvsp[-2].expr)->set_last( (yyvsp[0].expr) ); }
#line 11050 "Parser/parser.cc"
    break;

  case 74: /* field: FLOATING_DECIMALconstant field  */
#line 972 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( build_fieldSel( (yyloc), new ExpressionNode( build_field_name_FLOATING_DECIMALconstant( (yyloc), *(yyvsp[-1].tok) ) ), maybeMoveBuild( (yyvsp[0].expr) ) ) ); }
#line 11056 "Parser/parser.cc"
    break;

  case 75: /* field: FLOATING_DECIMALconstant '[' field_name_list ']'  */
#line 974 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( build_fieldSel( (yyloc), new ExpressionNode( build_field_name_FLOATING_DECIMALconstant( (yyloc), *(yyvsp[-3].tok) ) ), build_tuple( (yyloc), (yyvsp[-1].expr) ) ) ); }
#line 11062 "Parser/parser.cc"
    break;

  case 76: /* field: field_name '.' field  */
#line 976 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( build_fieldSel( (yyloc), (yyvsp[-2].expr), maybeMoveBuild( (yyvsp[0].expr) ) ) ); }
#line 11068 "Parser/parser.cc"
    break;

  case 77: /* field: field_name '.' '[' field_name_list ']'  */
#line 978 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( build_fieldSel( (yyloc), (yyvsp[-4].expr), build_tuple( (yyloc), (yyvsp[-1].expr) ) ) ); }
#line 11074 "Parser/parser.cc"
    break;

  case 78: /* field: field_name ARROW field  */
#line 980 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( build_pfieldSel( (yyloc), (yyvsp[-2].expr), maybeMoveBuild( (yyvsp[0].expr) ) ) ); }
#line 11080 "Parser/parser.cc"
    break;

  case 79: /* field: field_name ARROW '[' field_name_list ']'  */
#line 982 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( build_pfieldSel( (yyloc), (yyvsp[-4].expr), build_tuple( (yyloc), (yyvsp[-1].expr) ) ) ); }
#line 11086 "Parser/parser.cc"
    break;

  case 80: /* field_name: INTEGERconstant fraction_constants_opt  */
#line 987 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( build_field_name_fraction_constants( (yyloc), build_constantInteger( (yyloc), *(yyvsp[-1].tok) ), (yyvsp[0].expr) ) ); }
#line 11092 "Parser/parser.cc"
    break;

  case 81: /* field_name: FLOATINGconstant fraction_constants_opt  */
#line 989 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( build_field_name_fraction_constants( (yyloc), build_field_name_FLOATINGconstant( (yyloc), *(yyvsp[-1].tok) ), (yyvsp[0].expr) ) ); }
#line 11098 "Parser/parser.cc"
    break;

  case 82: /* field_name: identifier_at fraction_constants_opt  */
#line 991 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( build_field_name_fraction_constants( (yyloc), build_varref( (yylsp[-1]), (yyvsp[-1].tok) ), (yyvsp[0].expr) ) );	}
#line 11104 "Parser/parser.cc"
    break;

  case 83: /* field_name: '&' identifier_at fraction_constants_opt  */
#line 993 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( build_field_name_fraction_constants( (yyloc), build_varref( (yylsp[-1]), (yyvsp[-1].tok) ), (yyvsp[0].expr) ) );	}
#line 11110 "Parser/parser.cc"
    break;

  case 84: /* fraction_constants_opt: %empty  */
#line 998 "Parser/parser.yy"
                { (yyval.expr) = nullptr; }
#line 11116 "Parser/parser.cc"
    break;

  case 85: /* fraction_constants_opt: fraction_constants_opt FLOATING_FRACTIONconstant  */
#line 1000 "Parser/parser.yy"
                {
			ast::Expr * constant = build_field_name_FLOATING_FRACTIONconstant( (yyloc), *(yyvsp[0].tok) );
			(yyval.expr) = (yyvsp[-1].expr) != nullptr ? new ExpressionNode( build_fieldSel( (yyloc), (yyvsp[-1].expr), constant ) ) : new ExpressionNode( constant );
		}
#line 11125 "Parser/parser.cc"
    break;

  case 88: /* unary_expression: string_literal  */
#line 1012 "Parser/parser.yy"
                { (yyval.expr) = (yyvsp[0].expr); }
#line 11131 "Parser/parser.cc"
    break;

  case 89: /* unary_expression: EXTENSION cast_expression  */
#line 1014 "Parser/parser.yy"
                { (yyval.expr) = (yyvsp[0].expr)->set_extension( true ); }
#line 11137 "Parser/parser.cc"
    break;

  case 90: /* unary_expression: ptrref_operator cast_expression  */
#line 1019 "Parser/parser.yy"
                {
			switch ( (yyvsp[-1].oper) ) {
			case OperKinds::AddressOf:
				(yyval.expr) = new ExpressionNode( new ast::AddressExpr( maybeMoveBuild( (yyvsp[0].expr) ) ) );
				break;
			case OperKinds::PointTo:
				(yyval.expr) = new ExpressionNode( build_unary_val( (yyloc), (yyvsp[-1].oper), (yyvsp[0].expr) ) );
				break;
			case OperKinds::And:
				(yyval.expr) = new ExpressionNode( new ast::AddressExpr( new ast::AddressExpr( maybeMoveBuild( (yyvsp[0].expr) ) ) ) );
				break;
			default:
				assert( false );
			}
		}
#line 11157 "Parser/parser.cc"
    break;

  case 91: /* unary_expression: unary_operator cast_expression  */
#line 1035 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( build_unary_val( (yyloc), (yyvsp[-1].oper), (yyvsp[0].expr) ) ); }
#line 11163 "Parser/parser.cc"
    break;

  case 92: /* unary_expression: ICR unary_expression  */
#line 1037 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( build_unary_val( (yyloc), OperKinds::Incr, (yyvsp[0].expr) ) ); }
#line 11169 "Parser/parser.cc"
    break;

  case 93: /* unary_expression: DECR unary_expression  */
#line 1039 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( build_unary_val( (yyloc), OperKinds::Decr, (yyvsp[0].expr) ) ); }
#line 11175 "Parser/parser.cc"
    break;

  case 94: /* unary_expression: SIZEOF unary_expression  */
#line 1041 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( new ast::SizeofExpr( (yyloc), new ast::TypeofType( maybeMoveBuild( (yyvsp[0].expr) ) ) ) ); }
#line 11181 "Parser/parser.cc"
    break;

  case 95: /* unary_expression: SIZEOF '(' type_no_function ')'  */
#line 1043 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( new ast::SizeofExpr( (yyloc), maybeMoveBuildType( (yyvsp[-1].decl) ) ) ); }
#line 11187 "Parser/parser.cc"
    break;

  case 96: /* unary_expression: SIZEOF '(' attribute_list type_no_function ')'  */
#line 1045 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( new ast::SizeofExpr( (yyloc), maybeMoveBuildType( (yyvsp[-1].decl)->addQualifiers( (yyvsp[-2].decl) ) ) ) ); }
#line 11193 "Parser/parser.cc"
    break;

  case 97: /* unary_expression: alignof_operator unary_expression  */
#line 1047 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( new ast::AlignofExpr( (yyloc), new ast::TypeofType( maybeMoveBuild( (yyvsp[0].expr) ) ),
					(yyvsp[-1].oper) == OperKinds::AlignOf ? ast::AlignofExpr::Alignof : ast::AlignofExpr::__Alignof ) ); }
#line 11200 "Parser/parser.cc"
    break;

  case 98: /* unary_expression: alignof_operator '(' type_no_function ')'  */
#line 1050 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( new ast::AlignofExpr( (yyloc), maybeMoveBuildType( (yyvsp[-1].decl) ),
					(yyvsp[-3].oper) == OperKinds::AlignOf ? ast::AlignofExpr::Alignof : ast::AlignofExpr::__Alignof ) ); }
#line 11207 "Parser/parser.cc"
    break;

  case 99: /* unary_expression: SIZEOF '(' cfa_abstract_function ')'  */
#line 1056 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( new ast::SizeofExpr( (yyloc), maybeMoveBuildType( (yyvsp[-1].decl) ) ) ); }
#line 11213 "Parser/parser.cc"
    break;

  case 100: /* unary_expression: alignof_operator '(' cfa_abstract_function ')'  */
#line 1058 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( new ast::AlignofExpr( (yyloc), maybeMoveBuildType( (yyvsp[-1].decl) ),
					(yyvsp[-3].oper) == OperKinds::AlignOf ? ast::AlignofExpr::Alignof : ast::AlignofExpr::__Alignof ) ); }
#line 11220 "Parser/parser.cc"
    break;

  case 101: /* unary_expression: OFFSETOF '(' type_no_function ',' identifier ')'  */
#line 1061 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( build_offsetOf( (yyloc), (yyvsp[-3].decl), build_varref( (yylsp[-1]), (yyvsp[-1].tok) ) ) ); }
#line 11226 "Parser/parser.cc"
    break;

  case 102: /* unary_expression: TYPEID '(' type ')'  */
#line 1063 "Parser/parser.yy"
                {
			SemanticError( (yyloc), "typeid name is currently unimplemented." ); (yyval.expr) = nullptr;
			// $$ = new ExpressionNode( build_offsetOf( $3, build_varref( $5 ) ) );
		}
#line 11235 "Parser/parser.cc"
    break;

  case 103: /* unary_expression: COUNTOF unary_expression  */
#line 1068 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( new ast::CountofExpr( (yyloc), new ast::TypeofType( maybeMoveBuild( (yyvsp[0].expr) ) ) ) ); }
#line 11241 "Parser/parser.cc"
    break;

  case 104: /* unary_expression: COUNTOF '(' type_no_function ')'  */
#line 1070 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( new ast::CountofExpr( (yyloc), maybeMoveBuildType( (yyvsp[-1].decl) ) ) ); }
#line 11247 "Parser/parser.cc"
    break;

  case 105: /* alignof_operator: ALIGNOF  */
#line 1074 "Parser/parser.yy"
                                                                                        { (yyval.oper) = OperKinds::AlignOf; }
#line 11253 "Parser/parser.cc"
    break;

  case 106: /* alignof_operator: __ALIGNOF  */
#line 1075 "Parser/parser.yy"
                                                                                        { (yyval.oper) = OperKinds::__AlignOf; }
#line 11259 "Parser/parser.cc"
    break;

  case 107: /* ptrref_operator: '*'  */
#line 1079 "Parser/parser.yy"
                                                                                                { (yyval.oper) = OperKinds::PointTo; }
#line 11265 "Parser/parser.cc"
    break;

  case 108: /* ptrref_operator: '&'  */
#line 1080 "Parser/parser.yy"
                                                                                        { (yyval.oper) = OperKinds::AddressOf; }
#line 11271 "Parser/parser.cc"
    break;

  case 109: /* ptrref_operator: ANDAND  */
#line 1082 "Parser/parser.yy"
                                                                                        { (yyval.oper) = OperKinds::And; }
#line 11277 "Parser/parser.cc"
    break;

  case 110: /* unary_operator: '+'  */
#line 1086 "Parser/parser.yy"
                                                                                                { (yyval.oper) = OperKinds::UnPlus; }
#line 11283 "Parser/parser.cc"
    break;

  case 111: /* unary_operator: '-'  */
#line 1087 "Parser/parser.yy"
                                                                                        { (yyval.oper) = OperKinds::UnMinus; }
#line 11289 "Parser/parser.cc"
    break;

  case 112: /* unary_operator: '!'  */
#line 1088 "Parser/parser.yy"
                                                                                        { (yyval.oper) = OperKinds::Neg; }
#line 11295 "Parser/parser.cc"
    break;

  case 113: /* unary_operator: '~'  */
#line 1089 "Parser/parser.yy"
                                                                                        { (yyval.oper) = OperKinds::BitNeg; }
#line 11301 "Parser/parser.cc"
    break;

  case 115: /* cast_expression: '(' type_no_function ')' cast_expression  */
#line 1095 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( build_cast( (yyloc), (yyvsp[-2].decl), (yyvsp[0].expr) ) ); }
#line 11307 "Parser/parser.cc"
    break;

  case 116: /* cast_expression: '(' aggregate_control '&' ')' cast_expression  */
#line 1097 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( build_keyword_cast( (yyloc), (yyvsp[-3].aggKey), (yyvsp[0].expr) ) ); }
#line 11313 "Parser/parser.cc"
    break;

  case 117: /* cast_expression: '(' aggregate_control '*' ')' cast_expression  */
#line 1099 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( build_keyword_cast( (yyloc), (yyvsp[-3].aggKey), (yyvsp[0].expr) ) ); }
#line 11319 "Parser/parser.cc"
    break;

  case 118: /* cast_expression: '(' VIRTUAL ')' cast_expression  */
#line 1101 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( new ast::VirtualCastExpr( (yyloc), maybeMoveBuild( (yyvsp[0].expr) ), nullptr ) ); }
#line 11325 "Parser/parser.cc"
    break;

  case 119: /* cast_expression: '(' VIRTUAL type_no_function ')' cast_expression  */
#line 1103 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( new ast::VirtualCastExpr( (yyloc), maybeMoveBuild( (yyvsp[0].expr) ), maybeMoveBuildType( (yyvsp[-2].decl) ) ) ); }
#line 11331 "Parser/parser.cc"
    break;

  case 120: /* cast_expression: '(' RETURN type_no_function ')' cast_expression  */
#line 1105 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( build_cast( (yyloc), (yyvsp[-2].decl), (yyvsp[0].expr), ast::ReturnCast ) ); }
#line 11337 "Parser/parser.cc"
    break;

  case 121: /* cast_expression: '(' COERCE type_no_function ')' cast_expression  */
#line 1107 "Parser/parser.yy"
                { SemanticError( (yyloc), "Coerce cast is currently unimplemented." ); (yyval.expr) = nullptr; }
#line 11343 "Parser/parser.cc"
    break;

  case 122: /* cast_expression: '(' qualifier_cast_list ')' cast_expression  */
#line 1109 "Parser/parser.yy"
                { SemanticError( (yyloc), "Qualifier cast is currently unimplemented." ); (yyval.expr) = nullptr; }
#line 11349 "Parser/parser.cc"
    break;

  case 130: /* exponential_expression: exponential_expression '\\' cast_expression  */
#line 1129 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( build_binary_val( (yyloc), OperKinds::Exp, (yyvsp[-2].expr), (yyvsp[0].expr) ) ); }
#line 11355 "Parser/parser.cc"
    break;

  case 132: /* multiplicative_expression: multiplicative_expression '*' exponential_expression  */
#line 1135 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( build_binary_val( (yyloc), OperKinds::Mul, (yyvsp[-2].expr), (yyvsp[0].expr) ) ); }
#line 11361 "Parser/parser.cc"
    break;

  case 133: /* multiplicative_expression: multiplicative_expression '/' exponential_expression  */
#line 1137 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( build_binary_val( (yyloc), OperKinds::Div, (yyvsp[-2].expr), (yyvsp[0].expr) ) ); }
#line 11367 "Parser/parser.cc"
    break;

  case 134: /* multiplicative_expression: multiplicative_expression '%' exponential_expression  */
#line 1139 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( build_binary_val( (yyloc), OperKinds::Mod, (yyvsp[-2].expr), (yyvsp[0].expr) ) ); }
#line 11373 "Parser/parser.cc"
    break;

  case 136: /* additive_expression: additive_expression '+' multiplicative_expression  */
#line 1145 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( build_binary_val( (yyloc), OperKinds::Plus, (yyvsp[-2].expr), (yyvsp[0].expr) ) ); }
#line 11379 "Parser/parser.cc"
    break;

  case 137: /* additive_expression: additive_expression '-' multiplicative_expression  */
#line 1147 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( build_binary_val( (yyloc), OperKinds::Minus, (yyvsp[-2].expr), (yyvsp[0].expr) ) ); }
#line 11385 "Parser/parser.cc"
    break;

  case 139: /* shift_expression: shift_expression LS additive_expression  */
#line 1153 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( build_binary_val( (yyloc), OperKinds::LShift, (yyvsp[-2].expr), (yyvsp[0].expr) ) ); }
#line 11391 "Parser/parser.cc"
    break;

  case 140: /* shift_expression: shift_expression RS additive_expression  */
#line 1155 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( build_binary_val( (yyloc), OperKinds::RShift, (yyvsp[-2].expr), (yyvsp[0].expr) ) ); }
#line 11397 "Parser/parser.cc"
    break;

  case 142: /* relational_expression: relational_expression '<' shift_expression  */
#line 1161 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( build_binary_val( (yyloc), OperKinds::LThan, (yyvsp[-2].expr), (yyvsp[0].expr) ) ); }
#line 11403 "Parser/parser.cc"
    break;

  case 143: /* relational_expression: relational_expression '>' shift_expression  */
#line 1163 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( build_binary_val( (yyloc), OperKinds::GThan, (yyvsp[-2].expr), (yyvsp[0].expr) ) ); }
#line 11409 "Parser/parser.cc"
    break;

  case 144: /* relational_expression: relational_expression LE shift_expression  */
#line 1165 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( build_binary_val( (yyloc), OperKinds::LEThan, (yyvsp[-2].expr), (yyvsp[0].expr) ) ); }
#line 11415 "Parser/parser.cc"
    break;

  case 145: /* relational_expression: relational_expression GE shift_expression  */
#line 1167 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( build_binary_val( (yyloc), OperKinds::GEThan, (yyvsp[-2].expr), (yyvsp[0].expr) ) ); }
#line 11421 "Parser/parser.cc"
    break;

  case 147: /* equality_expression: equality_expression EQ relational_expression  */
#line 1173 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( build_binary_val( (yyloc), OperKinds::Eq, (yyvsp[-2].expr), (yyvsp[0].expr) ) ); }
#line 11427 "Parser/parser.cc"
    break;

  case 148: /* equality_expression: equality_expression NE relational_expression  */
#line 1175 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( build_binary_val( (yyloc), OperKinds::Neq, (yyvsp[-2].expr), (yyvsp[0].expr) ) ); }
#line 11433 "Parser/parser.cc"
    break;

  case 150: /* AND_expression: AND_expression '&' equality_expression  */
#line 1181 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( build_binary_val( (yyloc), OperKinds::BitAnd, (yyvsp[-2].expr), (yyvsp[0].expr) ) ); }
#line 11439 "Parser/parser.cc"
    break;

  case 152: /* exclusive_OR_expression: exclusive_OR_expression '^' AND_expression  */
#line 1187 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( build_binary_val( (yyloc), OperKinds::Xor, (yyvsp[-2].expr), (yyvsp[0].expr) ) ); }
#line 11445 "Parser/parser.cc"
    break;

  case 154: /* inclusive_OR_expression: inclusive_OR_expression '|' exclusive_OR_expression  */
#line 1193 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( build_binary_val( (yyloc), OperKinds::BitOr, (yyvsp[-2].expr), (yyvsp[0].expr) ) ); }
#line 11451 "Parser/parser.cc"
    break;

  case 156: /* logical_AND_expression: logical_AND_expression ANDAND inclusive_OR_expression  */
#line 1199 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( build_and_or( (yyloc), (yyvsp[-2].expr), (yyvsp[0].expr), ast::AndExpr ) ); }
#line 11457 "Parser/parser.cc"
    break;

  case 158: /* logical_OR_expression: logical_OR_expression OROR logical_AND_expression  */
#line 1205 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( build_and_or( (yyloc), (yyvsp[-2].expr), (yyvsp[0].expr), ast::OrExpr ) ); }
#line 11463 "Parser/parser.cc"
    break;

  case 160: /* conditional_expression: logical_OR_expression '?' comma_expression ':' conditional_expression  */
#line 1211 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( build_cond( (yyloc), (yyvsp[-4].expr), (yyvsp[-2].expr), (yyvsp[0].expr) ) ); }
#line 11469 "Parser/parser.cc"
    break;

  case 161: /* conditional_expression: logical_OR_expression '?' ':' conditional_expression  */
#line 1213 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( build_cond( (yyloc), (yyvsp[-3].expr), nullptr, (yyvsp[0].expr) ) ); }
#line 11475 "Parser/parser.cc"
    break;

  case 163: /* argument_expression_list_opt: %empty  */
#line 1222 "Parser/parser.yy"
                { (yyval.expr) = nullptr; }
#line 11481 "Parser/parser.cc"
    break;

  case 166: /* argument_expression_list: argument_expression_list ',' argument_expression  */
#line 1230 "Parser/parser.yy"
                { (yyval.expr) = (yyvsp[-2].expr)->set_last( (yyvsp[0].expr) ); }
#line 11487 "Parser/parser.cc"
    break;

  case 167: /* argument_expression: '?'  */
#line 1236 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( build_constantInteger( (yyloc), *new string( "2" ) ) ); }
#line 11493 "Parser/parser.cc"
    break;

  case 168: /* argument_expression: '?' identifier '=' assignment_expression  */
#line 1239 "Parser/parser.yy"
                { (yyval.expr) = (yyvsp[0].expr); }
#line 11499 "Parser/parser.cc"
    break;

  case 171: /* assignment_expression: unary_expression assignment_operator assignment_expression  */
#line 1247 "Parser/parser.yy"
                {
//			if ( $2 == OperKinds::AtAssn ) {
//				SemanticError( @$, "C @= assignment is currently unimplemented." ); $$ = nullptr;
//			} else {
				(yyval.expr) = new ExpressionNode( build_binary_val( (yyloc), (yyvsp[-1].oper), (yyvsp[-2].expr), (yyvsp[0].expr) ) );
//			} // if
		}
#line 11511 "Parser/parser.cc"
    break;

  case 172: /* assignment_expression: unary_expression '=' '{' initializer_list_opt comma_opt '}'  */
#line 1255 "Parser/parser.yy"
                { SemanticError( (yyloc), "Initializer assignment is currently unimplemented." ); (yyval.expr) = nullptr; }
#line 11517 "Parser/parser.cc"
    break;

  case 173: /* assignment_expression_opt: %empty  */
#line 1260 "Parser/parser.yy"
                { (yyval.expr) = nullptr; }
#line 11523 "Parser/parser.cc"
    break;

  case 177: /* simple_assignment_operator: '='  */
#line 1270 "Parser/parser.yy"
                                                                                                { (yyval.oper) = OperKinds::Assign; }
#line 11529 "Parser/parser.cc"
    break;

  case 178: /* simple_assignment_operator: ATassign  */
#line 1271 "Parser/parser.yy"
                                                                                        { (yyval.oper) = OperKinds::AtAssn; }
#line 11535 "Parser/parser.cc"
    break;

  case 179: /* compound_assignment_operator: EXPassign  */
#line 1275 "Parser/parser.yy"
                                                                                        { (yyval.oper) = OperKinds::ExpAssn; }
#line 11541 "Parser/parser.cc"
    break;

  case 180: /* compound_assignment_operator: MULTassign  */
#line 1276 "Parser/parser.yy"
                                                                                { (yyval.oper) = OperKinds::MulAssn; }
#line 11547 "Parser/parser.cc"
    break;

  case 181: /* compound_assignment_operator: DIVassign  */
#line 1277 "Parser/parser.yy"
                                                                                        { (yyval.oper) = OperKinds::DivAssn; }
#line 11553 "Parser/parser.cc"
    break;

  case 182: /* compound_assignment_operator: MODassign  */
#line 1278 "Parser/parser.yy"
                                                                                        { (yyval.oper) = OperKinds::ModAssn; }
#line 11559 "Parser/parser.cc"
    break;

  case 183: /* compound_assignment_operator: PLUSassign  */
#line 1279 "Parser/parser.yy"
                                                                                { (yyval.oper) = OperKinds::PlusAssn; }
#line 11565 "Parser/parser.cc"
    break;

  case 184: /* compound_assignment_operator: MINUSassign  */
#line 1280 "Parser/parser.yy"
                                                                                { (yyval.oper) = OperKinds::MinusAssn; }
#line 11571 "Parser/parser.cc"
    break;

  case 185: /* compound_assignment_operator: LSassign  */
#line 1281 "Parser/parser.yy"
                                                                                        { (yyval.oper) = OperKinds::LSAssn; }
#line 11577 "Parser/parser.cc"
    break;

  case 186: /* compound_assignment_operator: RSassign  */
#line 1282 "Parser/parser.yy"
                                                                                        { (yyval.oper) = OperKinds::RSAssn; }
#line 11583 "Parser/parser.cc"
    break;

  case 187: /* compound_assignment_operator: ANDassign  */
#line 1283 "Parser/parser.yy"
                                                                                        { (yyval.oper) = OperKinds::AndAssn; }
#line 11589 "Parser/parser.cc"
    break;

  case 188: /* compound_assignment_operator: ERassign  */
#line 1284 "Parser/parser.yy"
                                                                                        { (yyval.oper) = OperKinds::ERAssn; }
#line 11595 "Parser/parser.cc"
    break;

  case 189: /* compound_assignment_operator: ORassign  */
#line 1285 "Parser/parser.yy"
                                                                                        { (yyval.oper) = OperKinds::OrAssn; }
#line 11601 "Parser/parser.cc"
    break;

  case 190: /* tuple: '[' ',' ']'  */
#line 1293 "Parser/parser.yy"
                { SemanticError( (yyloc), "Empty tuple is meaningless." ); (yyval.expr) = nullptr; }
#line 11607 "Parser/parser.cc"
    break;

  case 191: /* tuple: '[' assignment_expression ',' ']'  */
#line 1295 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( build_tuple( (yyloc), (yyvsp[-2].expr) ) ); }
#line 11613 "Parser/parser.cc"
    break;

  case 192: /* tuple: '[' '@' comma_opt ']'  */
#line 1297 "Parser/parser.yy"
                { SemanticError( (yyloc), "Eliding tuple element with '@' is currently unimplemented." ); (yyval.expr) = nullptr; }
#line 11619 "Parser/parser.cc"
    break;

  case 193: /* tuple: '[' assignment_expression ',' tuple_expression_list comma_opt ']'  */
#line 1299 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( build_tuple( (yyloc), (yyvsp[-4].expr)->set_last( (yyvsp[-2].expr) ) ) ); }
#line 11625 "Parser/parser.cc"
    break;

  case 194: /* tuple: '[' '@' ',' tuple_expression_list comma_opt ']'  */
#line 1301 "Parser/parser.yy"
                { SemanticError( (yyloc), "Eliding tuple element with '@' is currently unimplemented." ); (yyval.expr) = nullptr; }
#line 11631 "Parser/parser.cc"
    break;

  case 196: /* tuple_expression_list: '@'  */
#line 1307 "Parser/parser.yy"
                { SemanticError( (yyloc), "Eliding tuple element with '@' is currently unimplemented." ); (yyval.expr) = nullptr; }
#line 11637 "Parser/parser.cc"
    break;

  case 197: /* tuple_expression_list: tuple_expression_list ',' assignment_expression  */
#line 1309 "Parser/parser.yy"
                { (yyval.expr) = (yyvsp[-2].expr)->set_last( (yyvsp[0].expr) ); }
#line 11643 "Parser/parser.cc"
    break;

  case 198: /* tuple_expression_list: tuple_expression_list ',' '@'  */
#line 1311 "Parser/parser.yy"
                { SemanticError( (yyloc), "Eliding tuple element with '@' is currently unimplemented." ); (yyval.expr) = nullptr; }
#line 11649 "Parser/parser.cc"
    break;

  case 200: /* comma_expression: comma_expression ',' assignment_expression  */
#line 1317 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( new ast::CommaExpr( (yyloc), maybeMoveBuild( (yyvsp[-2].expr) ), maybeMoveBuild( (yyvsp[0].expr) ) ) ); }
#line 11655 "Parser/parser.cc"
    break;

  case 201: /* comma_expression_opt: %empty  */
#line 1322 "Parser/parser.yy"
                { (yyval.expr) = nullptr; }
#line 11661 "Parser/parser.cc"
    break;

  case 216: /* statement: enable_disable_statement  */
#line 1343 "Parser/parser.yy"
                { SemanticError( (yyloc), "enable/disable statement is currently unimplemented." ); (yyval.stmt) = nullptr; }
#line 11667 "Parser/parser.cc"
    break;

  case 218: /* statement: DIRECTIVE  */
#line 1346 "Parser/parser.yy"
                { (yyval.stmt) = new StatementNode( build_directive( (yyloc), (yyvsp[0].tok) ) ); }
#line 11673 "Parser/parser.cc"
    break;

  case 219: /* labelled_statement: identifier_or_type_name ':' attribute_list_opt statement  */
#line 1352 "Parser/parser.yy"
                { (yyval.stmt) = (yyvsp[0].stmt)->add_label( (yyloc), (yyvsp[-3].tok), (yyvsp[-1].decl) ); }
#line 11679 "Parser/parser.cc"
    break;

  case 220: /* labelled_statement: identifier_or_type_name ':' attribute_list_opt error  */
#line 1354 "Parser/parser.yy"
                {
			SemanticError( (yyloc), "syntx error, label \"%s\" must be associated with a statement, "
						   "where a declaration, case, or default is not a statement.\n"
						   "Move the label or terminate with a semicolon.", (yyvsp[-3].tok).str->c_str() );
			(yyval.stmt) = nullptr;
		}
#line 11690 "Parser/parser.cc"
    break;

  case 221: /* compound_statement: '{' '}'  */
#line 1364 "Parser/parser.yy"
                { (yyval.stmt) = new StatementNode( build_compound( (yyloc), (StatementNode *)0 ) ); }
#line 11696 "Parser/parser.cc"
    break;

  case 222: /* compound_statement: '{' recovery_push local_label_declaration_opt statement_decl_list '}'  */
#line 1369 "Parser/parser.yy"
                { leaveRecoveryScope(); (yyval.stmt) = new StatementNode( build_compound( (yyloc), (yyvsp[-1].stmt) ) ); }
#line 11702 "Parser/parser.cc"
    break;

  case 224: /* statement_decl_list: statement_decl_list statement_decl  */
#line 1375 "Parser/parser.yy"
                { assert( (yyvsp[-1].stmt) ); (yyvsp[-1].stmt)->set_last( (yyvsp[0].stmt) ); (yyval.stmt) = (yyvsp[-1].stmt); }
#line 11708 "Parser/parser.cc"
    break;

  case 225: /* statement_decl: attribute_list_opt declaration  */
#line 1380 "Parser/parser.yy"
                { distAttr( (yyvsp[-1].decl), (yyvsp[0].decl) ); (yyval.stmt) = new StatementNode( (yyvsp[0].decl) ); }
#line 11714 "Parser/parser.cc"
    break;

  case 226: /* statement_decl: attribute_list_opt EXTENSION declaration  */
#line 1382 "Parser/parser.yy"
                { distAttr( (yyvsp[-2].decl), (yyvsp[0].decl) ); distExt( (yyvsp[0].decl) ); (yyval.stmt) = new StatementNode( (yyvsp[0].decl) ); }
#line 11720 "Parser/parser.cc"
    break;

  case 227: /* statement_decl: attribute_list_opt function_definition  */
#line 1384 "Parser/parser.yy"
                { distAttr( (yyvsp[-1].decl), (yyvsp[0].decl) ); (yyval.stmt) = new StatementNode( setExtent( (yyvsp[0].decl), (yylsp[0]) ) ); }
#line 11726 "Parser/parser.cc"
    break;

  case 228: /* statement_decl: attribute_list_opt EXTENSION function_definition  */
#line 1386 "Parser/parser.yy"
                { distAttr( (yyvsp[-2].decl), (yyvsp[0].decl) ); distExt( (yyvsp[0].decl) ); (yyval.stmt) = new StatementNode( setExtent( (yyvsp[0].decl), (yylsp[0]) ) ); }
#line 11732 "Parser/parser.cc"
    break;

  case 229: /* statement_decl: attribute_list_opt statement  */
#line 1388 "Parser/parser.yy"
                { (yyval.stmt) = (yyvsp[0].stmt)->addQualifiers( (yyvsp[-1].decl) ); }
#line 11738 "Parser/parser.cc"
    break;

  case 230: /* statement_decl: error  */
#line 1390 "Parser/parser.yy"
                { if ( ! LSP::enabled ) YYABORT; recoverFromSyntaxError(); (yyval.stmt) = new StatementNode( build_expr( (yyloc), nullptr ) ); }
#line 11744 "Parser/parser.cc"
    break;

  case 231: /* statement_list_nodecl: attribute_list_opt statement  */
#line 1395 "Parser/parser.yy"
                { (yyval.stmt) = (yyvsp[0].stmt)->addQualifiers( (yyvsp[-1].decl) ); }
#line 11750 "Parser/parser.cc"
    break;

  case 232: /* statement_list_nodecl: statement_list_nodecl attribute_list_opt statement  */
#line 1397 "Parser/parser.yy"
                { assert( (yyvsp[-2].stmt) ); (yyvsp[-2].stmt)->set_last( (yyvsp[0].stmt)->addQualifiers( (yyvsp[-1].decl) ) ); (yyval.stmt) = (yyvsp[-2].stmt); }
#line 11756 "Parser/parser.cc"
    break;

  case 233: /* statement_list_nodecl: statement_list_nodecl error  */
#line 1399 "Parser/parser.yy"
                {
			syntaxError( (yyloc), "illegal syntax, declarations only allowed at the start of the switch body,"
						 " i.e., after the '{'." );
			recoverFromSyntaxError();
			(yyval.stmt) = (yyvsp[-1].stmt);
		}
#line 11767 "Parser/parser.cc"
    break;

  case 234: /* expression_statement: comma_expression_opt ';'  */
#line 1409 "Parser/parser.yy"
                { (yyval.stmt) = new StatementNode( build_expr( (yyloc), (yyvsp[-1].expr) ) ); }
#line 11773 "Parser/parser.cc"
    break;

  case 235: /* selection_statement: IF '(' conditional_declaration ')' statement  */
#line 1439 "Parser/parser.yy"
                { (yyval.stmt) = new StatementNode( build_if( (yyloc), (yyvsp[-2].ifctrl), maybe_build_compound( (yyloc), (yyvsp[0].stmt) ), nullptr ) ); }
#line 11779 "Parser/parser.cc"
    break;

  case 236: /* selection_statement: IF '(' conditional_declaration ')' statement elif_clause  */
#line 1441 "Parser/parser.yy"
                { (yyval.stmt) = new StatementNode( build_if( (yyloc), (yyvsp[-3].ifctrl), maybe_build_compound( (yyloc), (yyvsp[-1].stmt) ), maybe_build_compound( (yyloc), (yyvsp[0].stmt) ) ) ); }
#line 11785 "Parser/parser.cc"
    break;

  case 237: /* selection_statement: SWITCH '(' comma_expression ')' case_clause  */
#line 1443 "Parser/parser.yy"
                { (yyval.stmt) = new StatementNode( build_switch( (yyloc), true, (yyvsp[-2].expr), (yyvsp[0].clause) ) ); }
#line 11791 "Parser/parser.cc"
    break;

  case 238: /* selection_statement: SWITCH '(' comma_expression ')' '{' recovery_push declaration_list_opt switch_clause_list_opt '}'  */
#line 1445 "Parser/parser.yy"
                {
			leaveRecoveryScope();
			StatementNode *sw = new StatementNode( build_switch( (yyloc), true, (yyvsp[-6].expr), (yyvsp[-1].clause) ) );
			// The semantics of the declaration list is changed to include associated initialization, which is performed
			// *before* the transfer to the appropriate case clause by hoisting the declarations into a compound
			// statement around the switch.  Statements after the initial declaration list can never be executed, and
			// therefore, are removed from the grammar even though C allows it. The change also applies to choose
			// statement.
			(yyval.stmt) = (yyvsp[-2].decl) ? new StatementNode( build_compound( (yyloc), (new StatementNode( (yyvsp[-2].decl) ))->set_last( sw ) ) ) : sw;
		}
#line 11806 "Parser/parser.cc"
    break;

  case 239: /* selection_statement: SWITCH '(' comma_expression ')' '{' error '}'  */
#line 1456 "Parser/parser.yy"
                { SemanticError( (yyloc), "syntax error, declarations can only appear before the list of case clauses." ); (yyval.stmt) = nullptr; }
#line 11812 "Parser/parser.cc"
    break;

  case 240: /* selection_statement: CHOOSE '(' comma_expression ')' case_clause  */
#line 1458 "Parser/parser.yy"
                { (yyval.stmt) = new StatementNode( build_switch( (yyloc), false, (yyvsp[-2].expr), (yyvsp[0].clause) ) ); }
#line 11818 "Parser/parser.cc"
    break;

  case 241: /* selection_statement: CHOOSE '(' comma_expression ')' '{' recovery_push declaration_list_opt switch_clause_list_opt '}'  */
#line 1460 "Parser/parser.yy"
                {
			leaveRecoveryScope();
			StatementNode *sw = new StatementNode( build_switch( (yyloc), false, (yyvsp[-6].expr), (yyvsp[-1].clause) ) );
			(yyval.stmt) = (yyvsp[-2].decl) ? new StatementNode( build_compound( (yyloc), (new StatementNode( (yyvsp[-2].decl) ))->set_last( sw ) ) ) : sw;
		}
#line 11828 "Parser/parser.cc"
    break;

  case 242: /* selection_statement: CHOOSE '(' comma_expression ')' '{' error '}'  */
#line 1466 "Parser/parser.yy"
                { SemanticError( (yyloc), "illegal syntax, declarations can only appear before the list of case clauses." ); (yyval.stmt) = nullptr; }
#line 11834 "Parser/parser.cc"
    break;

  case 243: /* elif_clause: ELIF '(' conditional_declaration ')' statement  */
#line 1471 "Parser/parser.yy"
                { (yyval.stmt) = new StatementNode( build_if( (yyloc), (yyvsp[-2].ifctrl), maybe_build_compound( (yyloc), (yyvsp[0].stmt) ), nullptr ) ); }
#line 11840 "Parser/parser.cc"
    break;

  case 244: /* elif_clause: ELIF '(' conditional_declaration ')' statement elif_clause  */
#line 1473 "Parser/parser.yy"
                { (yyval.stmt) = new StatementNode( build_if( (yyloc), (yyvsp[-3].ifctrl), maybe_build_compound( (yyloc), (yyvsp[-1].stmt) ), (yyvsp[0].stmt) ) ); }
#line 11846 "Parser/parser.cc"
    break;

  case 245: /* elif_clause: ELSE statement  */
#line 1475 "Parser/parser.yy"
                { (yyval.stmt) = maybe_build_compound( (yyloc), (yyvsp[0].stmt) ); }
#line 11852 "Parser/parser.cc"
    break;

  case 246: /* conditional_declaration: comma_expression  */
#line 1480 "Parser/parser.yy"
                { (yyval.ifctrl) = new CondCtrl( nullptr, (yyvsp[0].expr) ); }
#line 11858 "Parser/parser.cc"
    break;

  case 247: /* conditional_declaration: c_declaration  */
#line 1482 "Parser/parser.yy"
                { (yyval.ifctrl) = new CondCtrl( (yyvsp[0].decl), nullptr ); }
#line 11864 "Parser/parser.cc"
    break;

  case 248: /* conditional_declaration: cfa_declaration  */
#line 1484 "Parser/parser.yy"
                { (yyval.ifctrl) = new CondCtrl( (yyvsp[0].decl), nullptr ); }
#line 11870 "Parser/parser.cc"
    break;

  case 249: /* conditional_declaration: declaration comma_expression  */
#line 1486 "Parser/parser.yy"
                { (yyval.ifctrl) = new CondCtrl( (yyvsp[-1].decl), (yyvsp[0].expr) ); }
#line 11876 "Parser/parser.cc"
    break;

  case 250: /* case_value: constant_expression  */
#line 1493 "Parser/parser.yy"
                                                                                { (yyval.expr) = (yyvsp[0].expr); }
#line 11882 "Parser/parser.cc"
    break;

  case 251: /* case_value: constant_expression ELLIPSIS constant_expression  */
#line 1495 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( new ast::RangeExpr( (yyloc), maybeMoveBuild( (yyvsp[-2].expr) ), maybeMoveBuild( (yyvsp[0].expr) ) ) ); }
#line 11888 "Parser/parser.cc"
    break;

  case 253: /* case_value_list: case_value  */
#line 1500 "Parser/parser.yy"
                                                                                        { (yyval.clause) = new ClauseNode( build_case( (yyloc), (yyvsp[0].expr) ) ); }
#line 11894 "Parser/parser.cc"
    break;

  case 254: /* case_value_list: case_value_list ',' case_value  */
#line 1502 "Parser/parser.yy"
                                                                { (yyval.clause) = (yyvsp[-2].clause)->set_last( new ClauseNode( build_case( (yyloc), (yyvsp[0].expr) ) ) ); }
#line 11900 "Parser/parser.cc"
    break;

  case 255: /* case_label: CASE error  */
#line 1507 "Parser/parser.yy"
                { SemanticError( (yyloc), "illegal syntax, case list missing after case." ); (yyval.clause) = nullptr; }
#line 11906 "Parser/parser.cc"
    break;

  case 256: /* case_label: CASE case_value_list ':'  */
#line 1508 "Parser/parser.yy"
                                                                        { (yyval.clause) = (yyvsp[-1].clause); }
#line 11912 "Parser/parser.cc"
    break;

  case 257: /* case_label: CASE case_value_list error  */
#line 1510 "Parser/parser.yy"
                { SemanticError( (yyloc), "illegal syntax, colon missing after case list." ); (yyval.clause) = nullptr; }
#line 11918 "Parser/parser.cc"
    break;

  case 258: /* case_label: DEFAULT ':'  */
#line 1511 "Parser/parser.yy"
                                                                                { (yyval.clause) = new ClauseNode( build_default( (yyloc) ) ); }
#line 11924 "Parser/parser.cc"
    break;

  case 259: /* case_label: DEFAULT error  */
#line 1514 "Parser/parser.yy"
                { SemanticError( (yyloc), "illegal syntax, colon missing after default." ); (yyval.clause) = nullptr; }
#line 11930 "Parser/parser.cc"
    break;

  case 261: /* case_label_list: case_label_list case_label  */
#line 1519 "Parser/parser.yy"
                                                                { (yyval.clause) = (yyvsp[-1].clause)->set_last( (yyvsp[0].clause) ); }
#line 11936 "Parser/parser.cc"
    break;

  case 262: /* case_clause: case_label_list statement  */
#line 1523 "Parser/parser.yy"
                                                                        { (yyval.clause) = (yyvsp[-1].clause)->append_last_case( maybe_build_compound( (yyloc), (yyvsp[0].stmt) ) ); }
#line 11942 "Parser/parser.cc"
    break;

  case 263: /* switch_clause_list_opt: %empty  */
#line 1528 "Parser/parser.yy"
                { (yyval.clause) = nullptr; }
#line 11948 "Parser/parser.cc"
    break;

  case 265: /* switch_clause_list: case_label_list statement_list_nodecl  */
#line 1534 "Parser/parser.yy"
                { (yyval.clause) = (yyvsp[-1].clause)->append_last_case( new StatementNode( build_compound( (yyloc), (yyvsp[0].stmt) ) ) ); }
#line 11954 "Parser/parser.cc"
    break;

  case 266: /* switch_clause_list: switch_clause_list case_label_list statement_list_nodecl  */
#line 1536 "Parser/parser.yy"
                { (yyval.clause) = (yyvsp[-2].clause)->set_last( (yyvsp[-1].clause)->append_last_case( new StatementNode( build_compound( (yyloc), (yyvsp[0].stmt) ) ) ) ); }
#line 11960 "Parser/parser.cc"
    break;

  case 267: /* iteration_statement: WHILE '(' ')' statement  */
#line 1541 "Parser/parser.yy"
                { (yyval.stmt) = new StatementNode( build_while( (yyloc), new CondCtrl( nullptr, NEW_ONE ), maybe_build_compound( (yyloc), (yyvsp[0].stmt) ) ) ); }
#line 11966 "Parser/parser.cc"
    break;

  case 268: /* iteration_statement: WHILE '(' ')' statement ELSE statement  */
#line 1543 "Parser/parser.yy"
                {
			(yyval.stmt) = new StatementNode( build_while( (yyloc), new CondCtrl( nullptr, NEW_ONE ), maybe_build_compound( (yyloc), (yyvsp[-2].stmt) ) ) );
			SemanticWarning( (yyloc), Warning::SuperfluousElse );
		}
#line 11975 "Parser/parser.cc"
    break;

  case 269: /* iteration_statement: WHILE '(' conditional_declaration ')' statement  */
#line 1548 "Parser/parser.yy"
                { (yyval.stmt) = new StatementNode( build_while( (yyloc), (yyvsp[-2].ifctrl), maybe_build_compound( (yyloc), (yyvsp[0].stmt) ) ) ); }
#line 11981 "Parser/parser.cc"
    break;

  case 270: /* iteration_statement: WHILE '(' conditional_declaration ')' statement ELSE statement  */
#line 1550 "Parser/parser.yy"
                { (yyval.stmt) = new StatementNode( build_while( (yyloc), (yyvsp[-4].ifctrl), maybe_build_compound( (yyloc), (yyvsp[-2].stmt) ), maybe_build_compound( (yyloc), (yyvsp[0].stmt) ) ) ); }
#line 11987 "Parser/parser.cc"
    break;

  case 271: /* iteration_statement: DO statement WHILE '(' ')' ';'  */
#line 1552 "Parser/parser.yy"
                { (yyval.stmt) = new StatementNode( build_do_while( (yyloc), NEW_ONE, maybe_build_compound( (yyloc), (yyvsp[-4].stmt) ) ) ); }
#line 11993 "Parser/parser.cc"
    break;

  case 272: /* iteration_statement: DO statement WHILE '(' ')' ELSE statement  */
#line 1554 "Parser/parser.yy"
                {
			(yyval.stmt) = new StatementNode( build_do_while( (yyloc), NEW_ONE, maybe_build_compound( (yyloc), (yyvsp[-5].stmt) ) ) );
			SemanticWarning( (yyloc), Warning::SuperfluousElse );
		}
#line 12002 "Parser/parser.cc"
    break;

  case 273: /* iteration_statement: DO statement WHILE '(' comma_expression ')' ';'  */
#line 1559 "Parser/parser.yy"
                { (yyval.stmt) = new StatementNode( build_do_while( (yyloc), (yyvsp[-2].expr), maybe_build_compound( (yyloc), (yyvsp[-5].stmt) ) ) ); }
#line 12008 "Parser/parser.cc"
    break;

  case 274: /* iteration_statement: DO statement WHILE '(' comma_expression ')' ELSE statement  */
#line 1561 "Parser/parser.yy"
                { (yyval.stmt) = new StatementNode( build_do_while( (yyloc), (yyvsp[-3].expr), maybe_build_compound( (yyloc), (yyvsp[-6].stmt) ), maybe_build_compound( (yyloc), (yyvsp[0].stmt) ) ) ); }
#line 12014 "Parser/parser.cc"
    break;

  case 275: /* iteration_statement: FOR '(' ')' statement  */
#line 1563 "Parser/parser.yy"
                { (yyval.stmt) = new StatementNode( build_for( (yyloc), new ForCtrl( nullptr, nullptr, nullptr ), maybe_build_compound( (yyloc), (yyvsp[0].stmt) ) ) ); }
#line 12020 "Parser/parser.cc"
    break;

  case 276: /* iteration_statement: FOR '(' ')' statement ELSE statement  */
#line 1565 "Parser/parser.yy"
                {
			(yyval.stmt) = new StatementNode( build_for( (yyloc), new ForCtrl( nullptr, nullptr, nullptr ), maybe_build_compound( (yyloc), (yyvsp[-2].stmt) ) ) );
			SemanticWarning( (yyloc), Warning::SuperfluousElse );
		}
#line 12029 "Parser/parser.cc"
    break;

  case 277: /* iteration_statement: FOR '(' for_control_expression_list ')' statement  */
#line 1570 "Parser/parser.yy"
                { (yyval.stmt) = new StatementNode( build_for( (yyloc), (yyvsp[-2].forctrl), maybe_build_compound( (yyloc), (yyvsp[0].stmt) ) ) ); }
#line 12035 "Parser/parser.cc"
    break;

  case 278: /* iteration_statement: FOR '(' for_control_expression_list ')' statement ELSE statement  */
#line 1572 "Parser/parser.yy"
                { (yyval.stmt) = new StatementNode( build_for( (yyloc), (yyvsp[-4].forctrl), maybe_build_compound( (yyloc), (yyvsp[-2].stmt) ), maybe_build_compound( (yyloc), (yyvsp[0].stmt) ) ) ); }
#line 12041 "Parser/parser.cc"
    break;

  case 280: /* for_control_expression_list: for_control_expression_list ':' for_control_expression  */
#line 1582 "Parser/parser.yy"
                {
			(yyvsp[-2].forctrl)->init->set_last( (yyvsp[0].forctrl)->init );
			if ( (yyvsp[-2].forctrl)->condition ) {
				if ( (yyvsp[0].forctrl)->condition ) {
					(yyvsp[-2].forctrl)->condition->expr.reset( new ast::LogicalExpr( (yyloc), (yyvsp[-2].forctrl)->condition->expr.release(), (yyvsp[0].forctrl)->condition->expr.release(), ast::AndExpr ) );
				} // if
			} else (yyvsp[-2].forctrl)->condition = (yyvsp[0].forctrl)->condition;
			if ( (yyvsp[-2].forctrl)->change ) {
				if ( (yyvsp[0].forctrl)->change ) {
					(yyvsp[-2].forctrl)->change->expr.reset( new ast::CommaExpr( (yyloc), (yyvsp[-2].forctrl)->change->expr.release(), (yyvsp[0].forctrl)->change->expr.release() ) );
				} // if
			} else (yyvsp[-2].forctrl)->change = (yyvsp[0].forctrl)->change;
			(yyval.forctrl) = (yyvsp[-2].forctrl);
		}
#line 12060 "Parser/parser.cc"
    break;

  case 281: /* for_control_expression: ';' comma_expression_opt ';' comma_expression_opt  */
#line 1600 "Parser/parser.yy"
                { (yyval.forctrl) = new ForCtrl( nullptr, (yyvsp[-2].expr), (yyvsp[0].expr) ); }
#line 12066 "Parser/parser.cc"
    break;

  case 282: /* for_control_expression: comma_expression ';' comma_expression_opt ';' comma_expression_opt  */
#line 1602 "Parser/parser.yy"
                {
			(yyval.forctrl) = new ForCtrl( (yyvsp[-4].expr) ? new StatementNode( new ast::ExprStmt( (yyloc), maybeMoveBuild( (yyvsp[-4].expr) ) ) ) : nullptr, (yyvsp[-2].expr), (yyvsp[0].expr) );
		}
#line 12074 "Parser/parser.cc"
    break;

  case 283: /* for_control_expression: declaration comma_expression_opt ';' comma_expression_opt  */
#line 1606 "Parser/parser.yy"
                { (yyval.forctrl) = new ForCtrl( new StatementNode( (yyvsp[-3].decl) ), (yyvsp[-2].expr), (yyvsp[0].expr) ); }
#line 12080 "Parser/parser.cc"
    break;

  case 284: /* for_control_expression: '@' ';' comma_expression  */
#line 1609 "Parser/parser.yy"
                { (yyval.forctrl) = new ForCtrl( nullptr, (yyvsp[0].expr), nullptr ); }
#line 12086 "Parser/parser.cc"
    break;

  case 285: /* for_control_expression: '@' ';' comma_expression ';' comma_expression  */
#line 1611 "Parser/parser.yy"
                { (yyval.forctrl) = new ForCtrl( nullptr, (yyvsp[-2].expr), (yyvsp[0].expr) ); }
#line 12092 "Parser/parser.cc"
    break;

  case 286: /* for_control_expression: comma_expression  */
#line 1614 "Parser/parser.yy"
                { (yyval.forctrl) = forCtrl( (yyloc), (yyvsp[0].expr), new string( DeclarationNode::anonymous.newName() ), NEW_ZERO, OperKinds::LThan, (yyvsp[0].expr)->clone(), NEW_ONE ); }
#line 12098 "Parser/parser.cc"
    break;

  case 287: /* for_control_expression: updown comma_expression  */
#line 1616 "Parser/parser.yy"
                { (yyval.forctrl) = forCtrl( (yyloc), (yyvsp[0].expr), new string( DeclarationNode::anonymous.newName() ), UPDOWN( (yyvsp[-1].oper), NEW_ZERO, (yyvsp[0].expr)->clone() ), (yyvsp[-1].oper), UPDOWN( (yyvsp[-1].oper), (yyvsp[0].expr)->clone(), NEW_ZERO ), NEW_ONE ); }
#line 12104 "Parser/parser.cc"
    break;

  case 288: /* for_control_expression: comma_expression updownS comma_expression  */
#line 1619 "Parser/parser.yy"
                { (yyval.forctrl) = forCtrl( (yyloc), (yyvsp[-2].expr), new string( DeclarationNode::anonymous.newName() ), UPDOWN( (yyvsp[-1].oper), (yyvsp[-2].expr)->clone(), (yyvsp[0].expr) ), (yyvsp[-1].oper), UPDOWN( (yyvsp[-1].oper), (yyvsp[0].expr)->clone(), (yyvsp[-2].expr)->clone() ), NEW_ONE ); }
#line 12110 "Parser/parser.cc"
    break;

  case 289: /* for_control_expression: '@' updownS comma_expression  */
#line 1621 "Parser/parser.yy"
                {
			if ( (yyvsp[-1].oper) == OperKinds::LThan || (yyvsp[-1].oper) == OperKinds::LEThan ) { SemanticError( (yyloc), MISSING_LOW ); (yyval.forctrl) = nullptr; }
			else (yyval.forctrl) = forCtrl( (yyloc), (yyvsp[0].expr), new string( DeclarationNode::anonymous.newName() ), (yyvsp[0].expr)->clone(), (yyvsp[-1].oper), nullptr, NEW_ONE );
		}
#line 12119 "Parser/parser.cc"
    break;

  case 290: /* for_control_expression: comma_expression updownS '@'  */
#line 1626 "Parser/parser.yy"
                {
			if ( (yyvsp[-1].oper) == OperKinds::LThan || (yyvsp[-1].oper) == OperKinds::LEThan ) { SemanticError( (yyloc), MISSING_ANON_FIELD ); (yyval.forctrl) = nullptr; }
			else { SemanticError( (yyloc), MISSING_HIGH ); (yyval.forctrl) = nullptr; }
		}
#line 12128 "Parser/parser.cc"
    break;

  case 291: /* for_control_expression: comma_expression updownS comma_expression '~' comma_expression  */
#line 1632 "Parser/parser.yy"
                { (yyval.forctrl) = forCtrl( (yyloc), (yyvsp[-4].expr), new string( DeclarationNode::anonymous.newName() ), UPDOWN( (yyvsp[-3].oper), (yyvsp[-4].expr)->clone(), (yyvsp[-2].expr) ), (yyvsp[-3].oper), UPDOWN( (yyvsp[-3].oper), (yyvsp[-2].expr)->clone(), (yyvsp[-4].expr)->clone() ), (yyvsp[0].expr) ); }
#line 12134 "Parser/parser.cc"
    break;

  case 292: /* for_control_expression: '@' updownS comma_expression '~' comma_expression  */
#line 1634 "Parser/parser.yy"
                {
			if ( (yyvsp[-3].oper) == OperKinds::LThan || (yyvsp[-3].oper) == OperKinds::LEThan ) { SemanticError( (yyloc), MISSING_LOW ); (yyval.forctrl) = nullptr; }
			else (yyval.forctrl) = forCtrl( (yyloc), (yyvsp[-2].expr), new string( DeclarationNode::anonymous.newName() ), (yyvsp[-2].expr)->clone(), (yyvsp[-3].oper), nullptr, (yyvsp[0].expr) );
		}
#line 12143 "Parser/parser.cc"
    break;

  case 293: /* for_control_expression: comma_expression updownS '@' '~' comma_expression  */
#line 1639 "Parser/parser.yy"
                {
			if ( (yyvsp[-3].oper) == OperKinds::LThan || (yyvsp[-3].oper) == OperKinds::LEThan ) { SemanticError( (yyloc), MISSING_ANON_FIELD ); (yyval.forctrl) = nullptr; }
			else { SemanticError( (yyloc), MISSING_HIGH ); (yyval.forctrl) = nullptr; }
		}
#line 12152 "Parser/parser.cc"
    break;

  case 294: /* for_control_expression: comma_expression updownS comma_expression '~' '@'  */
#line 1644 "Parser/parser.yy"
                { SemanticError( (yyloc), MISSING_ANON_FIELD ); (yyval.forctrl) = nullptr; }
#line 12158 "Parser/parser.cc"
    break;

  case 295: /* for_control_expression: '@' updownS '@'  */
#line 1646 "Parser/parser.yy"
                { SemanticError( (yyloc), MISSING_ANON_FIELD ); (yyval.forctrl) = nullptr; }
#line 12164 "Parser/parser.cc"
    break;

  case 296: /* for_control_expression: '@' updownS comma_expression '~' '@'  */
#line 1648 "Parser/parser.yy"
                { SemanticError( (yyloc), MISSING_ANON_FIELD ); (yyval.forctrl) = nullptr; }
#line 12170 "Parser/parser.cc"
    break;

  case 297: /* for_control_expression: comma_expression updownS '@' '~' '@'  */
#line 1650 "Parser/parser.yy"
                { SemanticError( (yyloc), MISSING_ANON_FIELD ); (yyval.forctrl) = nullptr; }
#line 12176 "Parser/parser.cc"
    break;

  case 298: /* for_control_expression: '@' updownS '@' '~' '@'  */
#line 1652 "Parser/parser.yy"
                { SemanticError( (yyloc), MISSING_ANON_FIELD ); (yyval.forctrl) = nullptr; }
#line 12182 "Parser/parser.cc"
    break;

  case 299: /* for_control_expression: comma_expression ';' comma_expression  */
#line 1657 "Parser/parser.yy"
                { (yyval.forctrl) = forCtrl( (yyloc), (yyvsp[0].expr), (yyvsp[-2].expr), NEW_ZERO, OperKinds::LThan, (yyvsp[0].expr)->clone(), NEW_ONE ); }
#line 12188 "Parser/parser.cc"
    break;

  case 300: /* for_control_expression: comma_expression ';' updown comma_expression  */
#line 1659 "Parser/parser.yy"
                { (yyval.forctrl) = forCtrl( (yyloc), (yyvsp[0].expr), (yyvsp[-3].expr), UPDOWN( (yyvsp[-1].oper), NEW_ZERO, (yyvsp[0].expr)->clone() ), (yyvsp[-1].oper), UPDOWN( (yyvsp[-1].oper), (yyvsp[0].expr)->clone(), NEW_ZERO ), NEW_ONE ); }
#line 12194 "Parser/parser.cc"
    break;

  case 301: /* for_control_expression: comma_expression ';' comma_expression updownS comma_expression  */
#line 1662 "Parser/parser.yy"
                { (yyval.forctrl) = forCtrl( (yyloc), (yyvsp[-2].expr), (yyvsp[-4].expr), UPDOWN( (yyvsp[-1].oper), (yyvsp[-2].expr)->clone(), (yyvsp[0].expr) ), (yyvsp[-1].oper), UPDOWN( (yyvsp[-1].oper), (yyvsp[0].expr)->clone(), (yyvsp[-2].expr)->clone() ), NEW_ONE ); }
#line 12200 "Parser/parser.cc"
    break;

  case 302: /* for_control_expression: comma_expression ';' '@' updownS comma_expression  */
#line 1664 "Parser/parser.yy"
                {
			if ( (yyvsp[-1].oper) == OperKinds::LThan || (yyvsp[-1].oper) == OperKinds::LEThan ) { SemanticError( (yyloc), MISSING_LOW ); (yyval.forctrl) = nullptr; }
			else (yyval.forctrl) = forCtrl( (yyloc), (yyvsp[0].expr), (yyvsp[-4].expr), (yyvsp[0].expr)->clone(), (yyvsp[-1].oper), nullptr, NEW_ONE );
		}
#line 12209 "Parser/parser.cc"
    break;

  case 303: /* for_control_expression: comma_expression ';' comma_expression updownS '@'  */
#line 1669 "Parser/parser.yy"
                {
			if ( (yyvsp[-1].oper) == OperKinds::GThan || (yyvsp[-1].oper) == OperKinds::GEThan ) { SemanticError( (yyloc), MISSING_HIGH ); (yyval.forctrl) = nullptr; }
			else if ( (yyvsp[-1].oper) == OperKinds::LEThan ) { SemanticError( (yyloc), "illegal syntax, equality with missing high value is meaningless. Use \"~\"." ); (yyval.forctrl) = nullptr; }
			else (yyval.forctrl) = forCtrl( (yyloc), (yyvsp[-2].expr), (yyvsp[-4].expr), (yyvsp[-2].expr)->clone(), (yyvsp[-1].oper), nullptr, NEW_ONE );
		}
#line 12219 "Parser/parser.cc"
    break;

  case 304: /* for_control_expression: comma_expression ';' '@' updownS '@'  */
#line 1675 "Parser/parser.yy"
                { SemanticError( (yyloc), "illegal syntax, missing low/high value for ascending/descending range so index is uninitialized." ); (yyval.forctrl) = nullptr; }
#line 12225 "Parser/parser.cc"
    break;

  case 305: /* for_control_expression: comma_expression ';' comma_expression updownEq comma_expression  */
#line 1678 "Parser/parser.yy"
                { (yyval.forctrl) = forCtrl( (yyloc), (yyvsp[-2].expr), (yyvsp[-4].expr), UPDOWN( (yyvsp[-1].oper), (yyvsp[-2].expr)->clone(), (yyvsp[0].expr) ), (yyvsp[-1].oper), UPDOWN( (yyvsp[-1].oper), (yyvsp[0].expr)->clone(), (yyvsp[-2].expr)->clone() ), NEW_ONE ); }
#line 12231 "Parser/parser.cc"
    break;

  case 306: /* for_control_expression: comma_expression ';' comma_expression updownS comma_expression '~' comma_expression  */
#line 1681 "Parser/parser.yy"
                { (yyval.forctrl) = forCtrl( (yyloc), (yyvsp[-4].expr), (yyvsp[-6].expr), UPDOWN( (yyvsp[-3].oper), (yyvsp[-4].expr)->clone(), (yyvsp[-2].expr) ), (yyvsp[-3].oper), UPDOWN( (yyvsp[-3].oper), (yyvsp[-2].expr)->clone(), (yyvsp[-4].expr)->clone() ), (yyvsp[0].expr) ); }
#line 12237 "Parser/parser.cc"
    break;

  case 307: /* for_control_expression: comma_expression ';' '@' updownS comma_expression '~' comma_expression  */
#line 1683 "Parser/parser.yy"
                {
			if ( (yyvsp[-3].oper) == OperKinds::LThan || (yyvsp[-3].oper) == OperKinds::LEThan ) { SemanticError( (yyloc), MISSING_LOW ); (yyval.forctrl) = nullptr; }
			else (yyval.forctrl) = forCtrl( (yyloc), (yyvsp[-2].expr), (yyvsp[-6].expr), (yyvsp[-2].expr)->clone(), (yyvsp[-3].oper), nullptr, (yyvsp[0].expr) );
		}
#line 12246 "Parser/parser.cc"
    break;

  case 308: /* for_control_expression: comma_expression ';' comma_expression updownS '@' '~' comma_expression  */
#line 1688 "Parser/parser.yy"
                {
			if ( (yyvsp[-3].oper) == OperKinds::GThan || (yyvsp[-3].oper) == OperKinds::GEThan ) { SemanticError( (yyloc), MISSING_HIGH ); (yyval.forctrl) = nullptr; }
			else if ( (yyvsp[-3].oper) == OperKinds::LEThan ) { SemanticError( (yyloc), "illegal syntax, equality with missing high value is meaningless. Use \"~\"." ); (yyval.forctrl) = nullptr; }
			else (yyval.forctrl) = forCtrl( (yyloc), (yyvsp[-4].expr), (yyvsp[-6].expr), (yyvsp[-4].expr)->clone(), (yyvsp[-3].oper), nullptr, (yyvsp[0].expr) );
		}
#line 12256 "Parser/parser.cc"
    break;

  case 309: /* for_control_expression: comma_expression ';' comma_expression updownS comma_expression '~' '@'  */
#line 1694 "Parser/parser.yy"
                { (yyval.forctrl) = forCtrl( (yyloc), (yyvsp[-4].expr), (yyvsp[-6].expr), UPDOWN( (yyvsp[-3].oper), (yyvsp[-4].expr)->clone(), (yyvsp[-2].expr) ), (yyvsp[-3].oper), UPDOWN( (yyvsp[-3].oper), (yyvsp[-2].expr)->clone(), (yyvsp[-4].expr)->clone() ), nullptr ); }
#line 12262 "Parser/parser.cc"
    break;

  case 310: /* for_control_expression: comma_expression ';' '@' updownS comma_expression '~' '@'  */
#line 1696 "Parser/parser.yy"
                {
			if ( (yyvsp[-3].oper) == OperKinds::LThan || (yyvsp[-3].oper) == OperKinds::LEThan ) { SemanticError( (yyloc), MISSING_LOW ); (yyval.forctrl) = nullptr; }
			else (yyval.forctrl) = forCtrl( (yyloc), (yyvsp[-2].expr), (yyvsp[-6].expr), (yyvsp[-2].expr)->clone(), (yyvsp[-3].oper), nullptr, nullptr );
		}
#line 12271 "Parser/parser.cc"
    break;

  case 311: /* for_control_expression: comma_expression ';' comma_expression updownS '@' '~' '@'  */
#line 1701 "Parser/parser.yy"
                {
			if ( (yyvsp[-3].oper) == OperKinds::GThan || (yyvsp[-3].oper) == OperKinds::GEThan ) { SemanticError( (yyloc), MISSING_HIGH ); (yyval.forctrl) = nullptr; }
			else if ( (yyvsp[-3].oper) == OperKinds::LEThan ) { SemanticError( (yyloc), "illegal syntax, equality with missing high value is meaningless. Use \"~\"." ); (yyval.forctrl) = nullptr; }
			else (yyval.forctrl) = forCtrl( (yyloc), (yyvsp[-4].expr), (yyvsp[-6].expr), (yyvsp[-4].expr)->clone(), (yyvsp[-3].oper), nullptr, nullptr );
		}
#line 12281 "Parser/parser.cc"
    break;

  case 312: /* for_control_expression: comma_expression ';' '@' updownS '@' '~' '@'  */
#line 1707 "Parser/parser.yy"
                { SemanticError( (yyloc), "illegal syntax, missing low/high value for ascending/descending range so index is uninitialized." ); (yyval.forctrl) = nullptr; }
#line 12287 "Parser/parser.cc"
    break;

  case 313: /* for_control_expression: declaration comma_expression  */
#line 1710 "Parser/parser.yy"
                { (yyval.forctrl) = forCtrl( (yyloc), (yyvsp[-1].decl), NEW_ZERO, OperKinds::LThan, (yyvsp[0].expr), NEW_ONE ); }
#line 12293 "Parser/parser.cc"
    break;

  case 314: /* for_control_expression: declaration updown comma_expression  */
#line 1712 "Parser/parser.yy"
                { (yyval.forctrl) = forCtrl( (yyloc), (yyvsp[-2].decl), UPDOWN( (yyvsp[-1].oper), NEW_ZERO, (yyvsp[0].expr) ), (yyvsp[-1].oper), UPDOWN( (yyvsp[-1].oper), (yyvsp[0].expr)->clone(), NEW_ZERO ), NEW_ONE ); }
#line 12299 "Parser/parser.cc"
    break;

  case 315: /* for_control_expression: declaration comma_expression updownS comma_expression  */
#line 1715 "Parser/parser.yy"
                { (yyval.forctrl) = forCtrl( (yyloc), (yyvsp[-3].decl), UPDOWN( (yyvsp[-1].oper), (yyvsp[-2].expr)->clone(), (yyvsp[0].expr) ), (yyvsp[-1].oper), UPDOWN( (yyvsp[-1].oper), (yyvsp[0].expr)->clone(), (yyvsp[-2].expr)->clone() ), NEW_ONE ); }
#line 12305 "Parser/parser.cc"
    break;

  case 316: /* for_control_expression: declaration '@' updownS comma_expression  */
#line 1717 "Parser/parser.yy"
                {
			if ( (yyvsp[-1].oper) == OperKinds::LThan || (yyvsp[-1].oper) == OperKinds::LEThan ) { SemanticError( (yyloc), MISSING_LOW ); (yyval.forctrl) = nullptr; }
			else (yyval.forctrl) = forCtrl( (yyloc), (yyvsp[-3].decl), (yyvsp[0].expr), (yyvsp[-1].oper), nullptr, NEW_ONE );
		}
#line 12314 "Parser/parser.cc"
    break;

  case 317: /* for_control_expression: declaration comma_expression updownS '@'  */
#line 1722 "Parser/parser.yy"
                {
			if ( (yyvsp[-1].oper) == OperKinds::GThan || (yyvsp[-1].oper) == OperKinds::GEThan ) { SemanticError( (yyloc), MISSING_HIGH ); (yyval.forctrl) = nullptr; }
			else if ( (yyvsp[-1].oper) == OperKinds::LEThan ) { SemanticError( (yyloc), "illegal syntax, equality with missing high value is meaningless. Use \"~\"." ); (yyval.forctrl) = nullptr; }
			else (yyval.forctrl) = forCtrl( (yyloc), (yyvsp[-3].decl), (yyvsp[-2].expr), (yyvsp[-1].oper), nullptr, NEW_ONE );
		}
#line 12324 "Parser/parser.cc"
    break;

  case 318: /* for_control_expression: declaration comma_expression updownEq comma_expression  */
#line 1729 "Parser/parser.yy"
                { (yyval.forctrl) = forCtrl( (yyloc), (yyvsp[-3].decl), UPDOWN( (yyvsp[-1].oper), (yyvsp[-2].expr)->clone(), (yyvsp[0].expr) ), (yyvsp[-1].oper), UPDOWN( (yyvsp[-1].oper), (yyvsp[0].expr)->clone(), (yyvsp[-2].expr)->clone() ), NEW_ONE ); }
#line 12330 "Parser/parser.cc"
    break;

  case 319: /* for_control_expression: declaration comma_expression updownS comma_expression '~' comma_expression  */
#line 1732 "Parser/parser.yy"
                { (yyval.forctrl) = forCtrl( (yyloc), (yyvsp[-5].decl), UPDOWN( (yyvsp[-3].oper), (yyvsp[-4].expr), (yyvsp[-2].expr) ), (yyvsp[-3].oper), UPDOWN( (yyvsp[-3].oper), (yyvsp[-2].expr)->clone(), (yyvsp[-4].expr)->clone() ), (yyvsp[0].expr) ); }
#line 12336 "Parser/parser.cc"
    break;

  case 320: /* for_control_expression: declaration '@' updownS comma_expression '~' comma_expression  */
#line 1734 "Parser/parser.yy"
                {
			if ( (yyvsp[-3].oper) == OperKinds::LThan || (yyvsp[-3].oper) == OperKinds::LEThan ) { SemanticError( (yyloc), MISSING_LOW ); (yyval.forctrl) = nullptr; }
			else (yyval.forctrl) = forCtrl( (yyloc), (yyvsp[-5].decl), (yyvsp[-2].expr), (yyvsp[-3].oper), nullptr, (yyvsp[0].expr) );
		}
#line 12345 "Parser/parser.cc"
    break;

  case 321: /* for_control_expression: declaration comma_expression updownS '@' '~' comma_expression  */
#line 1739 "Parser/parser.yy"
                {
			if ( (yyvsp[-3].oper) == OperKinds::GThan || (yyvsp[-3].oper) == OperKinds::GEThan ) { SemanticError( (yyloc), MISSING_HIGH ); (yyval.forctrl) = nullptr; }
			else if ( (yyvsp[-3].oper) == OperKinds::LEThan ) { SemanticError( (yyloc), "illegal syntax, equality with missing high value is meaningless. Use \"~\"." ); (yyval.forctrl) = nullptr; }
			else (yyval.forctrl) = forCtrl( (yyloc), (yyvsp[-5].decl), (yyvsp[-4].expr), (yyvsp[-3].oper), nullptr, (yyvsp[0].expr) );
		}
#line 12355 "Parser/parser.cc"
    break;

  case 322: /* for_control_expression: declaration comma_expression updownS comma_expression '~' '@'  */
#line 1745 "Parser/parser.yy"
                { (yyval.forctrl) = forCtrl( (yyloc), (yyvsp[-5].decl), UPDOWN( (yyvsp[-3].oper), (yyvsp[-4].expr), (yyvsp[-2].expr) ), (yyvsp[-3].oper), UPDOWN( (yyvsp[-3].oper), (yyvsp[-2].expr)->clone(), (yyvsp[-4].expr)->clone() ), nullptr ); }
#line 12361 "Parser/parser.cc"
    break;

  case 323: /* for_control_expression: declaration '@' updownS comma_expression '~' '@'  */
#line 1747 "Parser/parser.yy"
                {
			if ( (yyvsp[-3].oper) == OperKinds::LThan || (yyvsp[-3].oper) == OperKinds::LEThan ) { SemanticError( (yyloc), MISSING_LOW ); (yyval.forctrl) = nullptr; }
			else (yyval.forctrl) = forCtrl( (yyloc), (yyvsp[-5].decl), (yyvsp[-2].expr), (yyvsp[-3].oper), nullptr, nullptr );
		}
#line 12370 "Parser/parser.cc"
    break;

  case 324: /* for_control_expression: declaration comma_expression updownS '@' '~' '@'  */
#line 1752 "Parser/parser.yy"
                {
			if ( (yyvsp[-3].oper) == OperKinds::GThan || (yyvsp[-3].oper) == OperKinds::GEThan ) { SemanticError( (yyloc), MISSING_HIGH ); (yyval.forctrl) = nullptr; }
			else if ( (yyvsp[-3].oper) == OperKinds::LEThan ) { SemanticError( (yyloc), "illegal syntax, equality with missing high value is meaningless. Use \"~\"." ); (yyval.forctrl) = nullptr; }
			else (yyval.forctrl) = forCtrl( (yyloc), (yyvsp[-5].decl), (yyvsp[-4].expr), (yyvsp[-3].oper), nullptr, nullptr );
		}
#line 12380 "Parser/parser.cc"
    break;

  case 325: /* for_control_expression: declaration '@' updownS '@' '~' '@'  */
#line 1758 "Parser/parser.yy"
                { SemanticError( (yyloc), "illegal syntax, missing low/high value for ascending/descending range so index is uninitialized." ); (yyval.forctrl) = nullptr; }
#line 12386 "Parser/parser.cc"
    break;

  case 326: /* for_control_expression: comma_expression ';' type_type_specifier  */
#line 1761 "Parser/parser.yy"
                {
			(yyval.forctrl) = enumRangeCtrl( (yyvsp[-2].expr), OperKinds::LEThan, new ExpressionNode( new ast::TypeExpr( (yyloc), (yyvsp[0].decl)->clone()->buildType() ) ), (yyvsp[0].decl) );
		}
#line 12394 "Parser/parser.cc"
    break;

  case 327: /* for_control_expression: comma_expression ';' updown enum_key  */
#line 1765 "Parser/parser.yy"
                {
			if ( (yyvsp[-1].oper) == OperKinds::GThan ) {
				SemanticError( (yyloc), "all enumeration ranges are equal (all values). Add an equal, e.g., ~=, -~=." ); (yyval.forctrl) = nullptr;
				(yyvsp[-1].oper) = OperKinds::GEThan;
			} // if
			(yyval.forctrl) = enumRangeCtrl( (yyvsp[-3].expr), (yyvsp[-1].oper), new ExpressionNode( new ast::TypeExpr( (yyloc), (yyvsp[0].decl)->clone()->buildType() ) ), (yyvsp[0].decl) );
		}
#line 12406 "Parser/parser.cc"
    break;

  case 328: /* enum_key: type_name  */
#line 1776 "Parser/parser.yy"
                {
			typedefTable.makeTypedef( *(yyvsp[0].type)->symbolic.name, "enum_type_nobody 1" );
			(yyval.decl) = DeclarationNode::newEnum( (yyvsp[0].type)->symbolic.name, nullptr, false, false );
		}
#line 12415 "Parser/parser.cc"
    break;

  case 329: /* enum_key: ENUM identifier  */
#line 1781 "Parser/parser.yy"
                {
			typedefTable.makeTypedef( *(yyvsp[0].tok), "enum_type_nobody 2" );
			(yyval.decl) = DeclarationNode::newEnum( (yyvsp[0].tok), nullptr, false, false );
		}
#line 12424 "Parser/parser.cc"
    break;

  case 330: /* enum_key: ENUM type_name  */
#line 1786 "Parser/parser.yy"
                {
			typedefTable.makeTypedef( *(yyvsp[0].type)->symbolic.name, "enum_type_nobody 3" );
			(yyval.decl) = DeclarationNode::newEnum( (yyvsp[0].type)->symbolic.name, nullptr, false, false );
		}
#line 12433 "Parser/parser.cc"
    break;

  case 331: /* updown: ErangeUpLt  */
#line 1797 "Parser/parser.yy"
                { (yyval.oper) = OperKinds::LThan; }
#line 12439 "Parser/parser.cc"
    break;

  case 332: /* updown: ErangeDownGt  */
#line 1799 "Parser/parser.yy"
                { (yyval.oper) = OperKinds::GThan; }
#line 12445 "Parser/parser.cc"
    break;

  case 333: /* updown: ErangeUpLe  */
#line 1801 "Parser/parser.yy"
                { (yyval.oper) = OperKinds::LEThan; }
#line 12451 "Parser/parser.cc"
    break;

  case 334: /* updown: ErangeDownGe  */
#line 1803 "Parser/parser.yy"
                { (yyval.oper) = OperKinds::GEThan; }
#line 12457 "Parser/parser.cc"
    break;

  case 335: /* updownS: '~'  */
#line 1808 "Parser/parser.yy"
                { (yyval.oper) = OperKinds::LThan; }
#line 12463 "Parser/parser.cc"
    break;

  case 337: /* updownEq: ErangeEq  */
#line 1814 "Parser/parser.yy"
                { (yyval.oper) = OperKinds::Eq; }
#line 12469 "Parser/parser.cc"
    break;

  case 338: /* updownEq: ErangeNe  */
#line 1816 "Parser/parser.yy"
                { (yyval.oper) = OperKinds::Neq; }
#line 12475 "Parser/parser.cc"
    break;

  case 339: /* updownEq: ErangeDownEq  */
#line 1818 "Parser/parser.yy"
                { (yyval.oper) = OperKinds::Eq; }
#line 12481 "Parser/parser.cc"
    break;

  case 340: /* updownEq: ErangeDownNe  */
#line 1820 "Parser/parser.yy"
                { (yyval.oper) = OperKinds::Neq; }
#line 12487 "Parser/parser.cc"
    break;

  case 341: /* jump_statement: GOTO identifier_or_type_name ';'  */
#line 1825 "Parser/parser.yy"
                { (yyval.stmt) = new StatementNode( build_branch( (yyloc), (yyvsp[-1].tok), ast::BranchStmt::Goto ) ); }
#line 12493 "Parser/parser.cc"
    break;

  case 342: /* jump_statement: GOTO '*' comma_expression ';'  */
#line 1829 "Parser/parser.yy"
                { (yyval.stmt) = new StatementNode( build_computedgoto( (yyvsp[-1].expr) ) ); }
#line 12499 "Parser/parser.cc"
    break;

  case 343: /* jump_statement: FALLTHROUGH ';'  */
#line 1832 "Parser/parser.yy"
                { (yyval.stmt) = new StatementNode( build_branch( (yyloc), ast::BranchStmt::FallThrough ) ); }
#line 12505 "Parser/parser.cc"
    break;

  case 344: /* jump_statement: FALLTHROUGH identifier_or_type_name ';'  */
#line 1834 "Parser/parser.yy"
                { (yyval.stmt) = new StatementNode( build_branch( (yyloc), (yyvsp[-1].tok), ast::BranchStmt::FallThrough ) ); }
#line 12511 "Parser/parser.cc"
    break;

  case 345: /* jump_statement: FALLTHROUGH DEFAULT ';'  */
#line 1836 "Parser/parser.yy"
                { (yyval.stmt) = new StatementNode( build_branch( (yyloc), ast::BranchStmt::FallThroughDefault ) ); }
#line 12517 "Parser/parser.cc"
    break;

  case 346: /* jump_statement: CONTINUE ';'  */
#line 1839 "Parser/parser.yy"
                { (yyval.stmt) = new StatementNode( build_branch( (yyloc), ast::BranchStmt::Continue ) ); }
#line 12523 "Parser/parser.cc"
    break;

  case 347: /* jump_statement: CONTINUE identifier_or_type_name ';'  */
#line 1843 "Parser/parser.yy"
                { (yyval.stmt) = new StatementNode( build_branch( (yyloc), (yyvsp[-1].tok), ast::BranchStmt::Continue ) ); }
#line 12529 "Parser/parser.cc"
    break;

  case 348: /* jump_statement: BREAK ';'  */
#line 1846 "Parser/parser.yy"
                { (yyval.stmt) = new StatementNode( build_branch( (yyloc), ast::BranchStmt::Break ) ); }
#line 12535 "Parser/parser.cc"
    break;

  case 349: /* jump_statement: BREAK identifier_or_type_name ';'  */
#line 1850 "Parser/parser.yy"
                { (yyval.stmt) = new StatementNode( build_branch( (yyloc), (yyvsp[-1].tok), ast::BranchStmt::Break ) ); }
#line 12541 "Parser/parser.cc"
    break;

  case 350: /* jump_statement: RETURN comma_expression_opt ';'  */
#line 1852 "Parser/parser.yy"
                { (yyval.stmt) = new StatementNode( build_return( (yyloc), (yyvsp[-1].expr) ) ); }
#line 12547 "Parser/parser.cc"
    break;

  case 351: /* jump_statement: RETURN '{' initializer_list_opt comma_opt '}' ';'  */
#line 1854 "Parser/parser.yy"
                { SemanticError( (yyloc), "Initializer return is currently unimplemented." ); (yyval.stmt) = nullptr; }
#line 12553 "Parser/parser.cc"
    break;

  case 352: /* jump_statement: SUSPEND ';'  */
#line 1856 "Parser/parser.yy"
                { (yyval.stmt) = new StatementNode( build_suspend( (yyloc), nullptr, ast::SuspendStmt::None ) ); }
#line 12559 "Parser/parser.cc"
    break;

  case 353: /* jump_statement: SUSPEND compound_statement  */
#line 1858 "Parser/parser.yy"
                { (yyval.stmt) = new StatementNode( build_suspend( (yyloc), (yyvsp[0].stmt), ast::SuspendStmt::None ) ); }
#line 12565 "Parser/parser.cc"
    break;

  case 354: /* jump_statement: SUSPEND COROUTINE ';'  */
#line 1860 "Parser/parser.yy"
                { (yyval.stmt) = new StatementNode( build_suspend( (yyloc), nullptr, ast::SuspendStmt::Coroutine ) ); }
#line 12571 "Parser/parser.cc"
    break;

  case 355: /* jump_statement: SUSPEND COROUTINE compound_statement  */
#line 1862 "Parser/parser.yy"
                { (yyval.stmt) = new StatementNode( build_suspend( (yyloc), (yyvsp[0].stmt), ast::SuspendStmt::Coroutine ) ); }
#line 12577 "Parser/parser.cc"
    break;

  case 356: /* jump_statement: SUSPEND GENERATOR ';'  */
#line 1864 "Parser/parser.yy"
                { (yyval.stmt) = new StatementNode( build_suspend( (yyloc), nullptr, ast::SuspendStmt::Generator ) ); }
#line 12583 "Parser/parser.cc"
    break;

  case 357: /* jump_statement: SUSPEND GENERATOR compound_statement  */
#line 1866 "Parser/parser.yy"
                { (yyval.stmt) = new StatementNode( build_suspend( (yyloc), (yyvsp[0].stmt), ast::SuspendStmt::Generator ) ); }
#line 12589 "Parser/parser.cc"
    break;

  case 358: /* jump_statement: THROW assignment_expression_opt ';'  */
#line 1868 "Parser/parser.yy"
                { (yyval.stmt) = new StatementNode( build_throw( (yyloc), (yyvsp[-1].expr) ) ); }
#line 12595 "Parser/parser.cc"
    break;

  case 359: /* jump_statement: THROWRESUME assignment_expression_opt ';'  */
#line 1870 "Parser/parser.yy"
                { (yyval.stmt) = new StatementNode( build_resume( (yyloc), (yyvsp[-1].expr) ) ); }
#line 12601 "Parser/parser.cc"
    break;

  case 360: /* jump_statement: THROWRESUME assignment_expression_opt AT assignment_expression ';'  */
#line 1872 "Parser/parser.yy"
                { (yyval.stmt) = new StatementNode( build_resume_at( (yyvsp[-3].expr), (yyvsp[-1].expr) ) ); }
#line 12607 "Parser/parser.cc"
    break;

  case 361: /* with_statement: WITH '(' type_list ')' statement  */
#line 1877 "Parser/parser.yy"
                { (yyval.stmt) = new StatementNode( build_with( (yyloc), (yyvsp[-2].expr), (yyvsp[0].stmt) ) ); }
#line 12613 "Parser/parser.cc"
    break;

  case 362: /* mutex_statement: MUTEX '(' argument_expression_list_opt ')' statement  */
#line 1883 "Parser/parser.yy"
                {
			if ( ! (yyvsp[-2].expr) ) { SemanticError( (yyloc), "illegal syntax, mutex argument list cannot be empty." ); (yyval.stmt) = nullptr; }
			(yyval.stmt) = new StatementNode( build_mutex( (yyloc), (yyvsp[-2].expr), (yyvsp[0].stmt) ) );
		}
#line 12622 "Parser/parser.cc"
    break;

  case 363: /* when_clause: WHEN '(' comma_expression ')'  */
#line 1890 "Parser/parser.yy"
                                                                { (yyval.expr) = (yyvsp[-1].expr); }
#line 12628 "Parser/parser.cc"
    break;

  case 364: /* when_clause_opt: %empty  */
#line 1895 "Parser/parser.yy"
                { (yyval.expr) = nullptr; }
#line 12634 "Parser/parser.cc"
    break;

  case 367: /* cast_expression_list: cast_expression_list ',' cast_expression  */
#line 1902 "Parser/parser.yy"
                { SemanticError( (yyloc), "List of mutex member is currently unimplemented." ); (yyval.expr) = nullptr; }
#line 12640 "Parser/parser.cc"
    break;

  case 368: /* timeout: TIMEOUT '(' comma_expression ')'  */
#line 1906 "Parser/parser.yy"
                                                                { (yyval.expr) = (yyvsp[-1].expr); }
#line 12646 "Parser/parser.cc"
    break;

  case 371: /* waitfor: WAITFOR '(' cast_expression ')'  */
#line 1915 "Parser/parser.yy"
                { (yyval.expr) = (yyvsp[-1].expr); }
#line 12652 "Parser/parser.cc"
    break;

  case 372: /* waitfor: WAITFOR '(' cast_expression_list ':' argument_expression_list_opt ')'  */
#line 1917 "Parser/parser.yy"
                { (yyval.expr) = (yyvsp[-3].expr)->set_last( (yyvsp[-1].expr) ); }
#line 12658 "Parser/parser.cc"
    break;

  case 373: /* wor_waitfor_clause: when_clause_opt waitfor statement  */
#line 1923 "Parser/parser.yy"
                { (yyval.wfs) = build_waitfor( (yyloc), new ast::WaitForStmt( (yyloc) ), (yyvsp[-2].expr), (yyvsp[-1].expr), maybe_build_compound( (yyloc), (yyvsp[0].stmt) ) ); }
#line 12664 "Parser/parser.cc"
    break;

  case 374: /* wor_waitfor_clause: wor_waitfor_clause wor when_clause_opt waitfor statement  */
#line 1925 "Parser/parser.yy"
                { (yyval.wfs) = build_waitfor( (yyloc), (yyvsp[-4].wfs), (yyvsp[-2].expr), (yyvsp[-1].expr), maybe_build_compound( (yyloc), (yyvsp[0].stmt) ) ); }
#line 12670 "Parser/parser.cc"
    break;

  case 375: /* wor_waitfor_clause: wor_waitfor_clause wor when_clause_opt ELSE statement  */
#line 1927 "Parser/parser.yy"
                { (yyval.wfs) = build_waitfor_else( (yyloc), (yyvsp[-4].wfs), (yyvsp[-2].expr), maybe_build_compound( (yyloc), (yyvsp[0].stmt) ) ); }
#line 12676 "Parser/parser.cc"
    break;

  case 376: /* wor_waitfor_clause: wor_waitfor_clause wor when_clause_opt timeout statement  */
#line 1929 "Parser/parser.yy"
                { (yyval.wfs) = build_waitfor_timeout( (yyloc), (yyvsp[-4].wfs), (yyvsp[-2].expr), (yyvsp[-1].expr), maybe_build_compound( (yyloc), (yyvsp[0].stmt) ) ); }
#line 12682 "Parser/parser.cc"
    break;

  case 377: /* wor_waitfor_clause: wor_waitfor_clause wor when_clause_opt timeout statement wor ELSE statement  */
#line 1932 "Parser/parser.yy"
                { SemanticError( (yyloc), "illegal syntax, else clause must be conditional after timeout or timeout never triggered." ); (yyval.wfs) = nullptr; }
#line 12688 "Parser/parser.cc"
    break;

  case 378: /* wor_waitfor_clause: wor_waitfor_clause wor when_clause_opt timeout statement wor when_clause ELSE statement  */
#line 1934 "Parser/parser.yy"
                { (yyval.wfs) = build_waitfor_else( (yyloc), build_waitfor_timeout( (yyloc), (yyvsp[-8].wfs), (yyvsp[-6].expr), (yyvsp[-5].expr), maybe_build_compound( (yyloc), (yyvsp[-4].stmt) ) ), (yyvsp[-2].expr), maybe_build_compound( (yyloc), (yyvsp[0].stmt) ) ); }
#line 12694 "Parser/parser.cc"
    break;

  case 379: /* waitfor_statement: wor_waitfor_clause  */
#line 1939 "Parser/parser.yy"
                { (yyval.stmt) = new StatementNode( (yyvsp[0].wfs) ); }
#line 12700 "Parser/parser.cc"
    break;

  case 382: /* waituntil: WAITUNTIL '(' comma_expression ')'  */
#line 1949 "Parser/parser.yy"
                { (yyval.expr) = (yyvsp[-1].expr); }
#line 12706 "Parser/parser.cc"
    break;

  case 383: /* waituntil_clause: when_clause_opt waituntil statement  */
#line 1954 "Parser/parser.yy"
                { (yyval.wucn) = build_waituntil_clause( (yyloc), (yyvsp[-2].expr), (yyvsp[-1].expr), maybe_build_compound( (yyloc), (yyvsp[0].stmt) ) ); }
#line 12712 "Parser/parser.cc"
    break;

  case 384: /* waituntil_clause: '(' wor_waituntil_clause ')'  */
#line 1956 "Parser/parser.yy"
                { (yyval.wucn) = (yyvsp[-1].wucn); }
#line 12718 "Parser/parser.cc"
    break;

  case 385: /* wand_waituntil_clause: waituntil_clause  */
#line 1961 "Parser/parser.yy"
                { (yyval.wucn) = (yyvsp[0].wucn); }
#line 12724 "Parser/parser.cc"
    break;

  case 386: /* wand_waituntil_clause: waituntil_clause wand wand_waituntil_clause  */
#line 1963 "Parser/parser.yy"
                { (yyval.wucn) = new ast::WaitUntilStmt::ClauseNode( ast::WaitUntilStmt::ClauseNode::Op::AND, (yyvsp[-2].wucn), (yyvsp[0].wucn) ); }
#line 12730 "Parser/parser.cc"
    break;

  case 387: /* wor_waituntil_clause: wand_waituntil_clause  */
#line 1968 "Parser/parser.yy"
                { (yyval.wucn) = (yyvsp[0].wucn); }
#line 12736 "Parser/parser.cc"
    break;

  case 388: /* wor_waituntil_clause: wor_waituntil_clause wor wand_waituntil_clause  */
#line 1970 "Parser/parser.yy"
                { (yyval.wucn) = new ast::WaitUntilStmt::ClauseNode( ast::WaitUntilStmt::ClauseNode::Op::OR, (yyvsp[-2].wucn), (yyvsp[0].wucn) ); }
#line 12742 "Parser/parser.cc"
    break;

  case 389: /* wor_waituntil_clause: wor_waituntil_clause wor when_clause_opt ELSE statement  */
#line 1972 "Parser/parser.yy"
                { (yyval.wucn) = new ast::WaitUntilStmt::ClauseNode( ast::WaitUntilStmt::ClauseNode::Op::LEFT_OR, (yyvsp[-4].wucn), build_waituntil_else( (yyloc), (yyvsp[-2].expr), maybe_build_compound( (yyloc), (yyvsp[0].stmt) ) ) ); }
#line 12748 "Parser/parser.cc"
    break;

  case 390: /* waituntil_statement: wor_waituntil_clause  */
#line 1977 "Parser/parser.yy"
                { (yyval.stmt) = new StatementNode( build_waituntil_stmt( (yyloc), (yyvsp[0].wucn) ) );	}
#line 12754 "Parser/parser.cc"
    break;

  case 391: /* corun_statement: CORUN statement  */
#line 1982 "Parser/parser.yy"
                { (yyval.stmt) = new StatementNode( build_corun( (yyloc), (yyvsp[0].stmt) ) ); }
#line 12760 "Parser/parser.cc"
    break;

  case 392: /* cofor_statement: COFOR '(' for_control_expression_list ')' statement  */
#line 1987 "Parser/parser.yy"
                { (yyval.stmt) = new StatementNode( build_cofor( (yyloc), (yyvsp[-2].forctrl), maybe_build_compound( (yyloc), (yyvsp[0].stmt) ) ) ); }
#line 12766 "Parser/parser.cc"
    break;

  case 393: /* exception_statement: TRY compound_statement handler_clause  */
#line 1992 "Parser/parser.yy"
                { (yyval.stmt) = new StatementNode( build_try( (yyloc), (yyvsp[-1].stmt), (yyvsp[0].clause), nullptr ) ); }
#line 12772 "Parser/parser.cc"
    break;

  case 394: /* exception_statement: TRY compound_statement finally_clause  */
#line 1994 "Parser/parser.yy"
                { (yyval.stmt) = new StatementNode( build_try( (yyloc), (yyvsp[-1].stmt), nullptr, (yyvsp[0].clause) ) ); }
#line 12778 "Parser/parser.cc"
    break;

  case 395: /* exception_statement: TRY compound_statement handler_clause finally_clause  */
#line 1996 "Parser/parser.yy"
                { (yyval.stmt) = new StatementNode( build_try( (yyloc), (yyvsp[-2].stmt), (yyvsp[-1].clause), (yyvsp[0].clause) ) ); }
#line 12784 "Parser/parser.cc"
    break;

  case 396: /* handler_clause: handler_key '(' exception_declaration handler_predicate_opt ')' compound_statement  */
#line 2001 "Parser/parser.yy"
                { (yyval.clause) = new ClauseNode( build_catch( (yyloc), (yyvsp[-5].except_kind), (yyvsp[-3].decl), (yyvsp[-2].expr), (yyvsp[0].stmt) ) ); }
#line 12790 "Parser/parser.cc"
    break;

  case 397: /* handler_clause: handler_clause handler_key '(' exception_declaration handler_predicate_opt ')' compound_statement  */
#line 2003 "Parser/parser.yy"
                { (yyval.clause) = (yyvsp[-6].clause)->set_last( new ClauseNode( build_catch( (yyloc), (yyvsp[-5].except_kind), (yyvsp[-3].decl), (yyvsp[-2].expr), (yyvsp[0].stmt) ) ) ); }
#line 12796 "Parser/parser.cc"
    break;

  case 398: /* handler_predicate_opt: %empty  */
#line 2008 "Parser/parser.yy"
                { (yyval.expr) = nullptr; }
#line 12802 "Parser/parser.cc"
    break;

  case 399: /* handler_predicate_opt: ';' conditional_expression  */
#line 2009 "Parser/parser.yy"
                                                                { (yyval.expr) = (yyvsp[0].expr); }
#line 12808 "Parser/parser.cc"
    break;

  case 400: /* handler_key: CATCH  */
#line 2013 "Parser/parser.yy"
                                                                                        { (yyval.except_kind) = ast::Terminate; }
#line 12814 "Parser/parser.cc"
    break;

  case 401: /* handler_key: RECOVER  */
#line 2014 "Parser/parser.yy"
                                                                                        { (yyval.except_kind) = ast::Terminate; }
#line 12820 "Parser/parser.cc"
    break;

  case 402: /* handler_key: CATCHRESUME  */
#line 2015 "Parser/parser.yy"
                                                                                { (yyval.except_kind) = ast::Resume; }
#line 12826 "Parser/parser.cc"
    break;

  case 403: /* handler_key: FIXUP  */
#line 2016 "Parser/parser.yy"
                                                                                        { (yyval.except_kind) = ast::Resume; }
#line 12832 "Parser/parser.cc"
    break;

  case 404: /* finally_clause: FINALLY compound_statement  */
#line 2020 "Parser/parser.yy"
                                                                        { (yyval.clause) = new ClauseNode( build_finally( (yyloc), (yyvsp[0].stmt) ) ); }
#line 12838 "Parser/parser.cc"
    break;

  case 406: /* exception_declaration: type_specifier_nobody declarator  */
#line 2027 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addType( (yyvsp[-1].decl) ); }
#line 12844 "Parser/parser.cc"
    break;

  case 407: /* exception_declaration: type_specifier_nobody variable_abstract_declarator  */
#line 2029 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addType( (yyvsp[-1].decl) ); }
#line 12850 "Parser/parser.cc"
    break;

  case 408: /* exception_declaration: cfa_abstract_declarator_tuple identifier  */
#line 2031 "Parser/parser.yy"
                { (yyval.decl) = setNameLoc( (yyvsp[-1].decl)->addName( (yyvsp[0].tok) ), (yylsp[0]) ); }
#line 12856 "Parser/parser.cc"
    break;

  case 413: /* asm_statement: ASM asm_volatile_opt '(' string_literal ')' ';'  */
#line 2046 "Parser/parser.yy"
                { (yyval.stmt) = new StatementNode( build_asm( (yyloc), (yyvsp[-4].is_volatile), (yyvsp[-2].expr), nullptr ) ); }
#line 12862 "Parser/parser.cc"
    break;

  case 414: /* asm_statement: ASM asm_volatile_opt '(' string_literal ':' asm_operands_opt ')' ';'  */
#line 2048 "Parser/parser.yy"
                { (yyval.stmt) = new StatementNode( build_asm( (yyloc), (yyvsp[-6].is_volatile), (yyvsp[-4].expr), (yyvsp[-2].expr) ) ); }
#line 12868 "Parser/parser.cc"
    break;

  case 415: /* asm_statement: ASM asm_volatile_opt '(' string_literal ':' asm_operands_opt ':' asm_operands_opt ')' ';'  */
#line 2050 "Parser/parser.yy"
                { (yyval.stmt) = new StatementNode( build_asm( (yyloc), (yyvsp[-8].is_volatile), (yyvsp[-6].expr), (yyvsp[-4].expr), (yyvsp[-2].expr) ) ); }
#line 12874 "Parser/parser.cc"
    break;

  case 416: /* asm_statement: ASM asm_volatile_opt '(' string_literal ':' asm_operands_opt ':' asm_operands_opt ':' asm_clobbers_list_opt ')' ';'  */
#line 2052 "Parser/parser.yy"
                { (yyval.stmt) = new StatementNode( build_asm( (yyloc), (yyvsp[-10].is_volatile), (yyvsp[-8].expr), (yyvsp[-6].expr), (yyvsp[-4].expr), (yyvsp[-2].expr) ) ); }
#line 12880 "Parser/parser.cc"
    break;

  case 417: /* asm_statement: ASM asm_volatile_opt GOTO '(' string_literal ':' ':' asm_operands_opt ':' asm_clobbers_list_opt ':' asm_label_list ')' ';'  */
#line 2054 "Parser/parser.yy"
                { (yyval.stmt) = new StatementNode( build_asm( (yyloc), (yyvsp[-12].is_volatile), (yyvsp[-9].expr), nullptr, (yyvsp[-6].expr), (yyvsp[-4].expr), (yyvsp[-2].labels) ) ); }
#line 12886 "Parser/parser.cc"
    break;

  case 418: /* asm_volatile_opt: %empty  */
#line 2059 "Parser/parser.yy"
                { (yyval.is_volatile) = false; }
#line 12892 "Parser/parser.cc"
    break;

  case 419: /* asm_volatile_opt: VOLATILE  */
#line 2061 "Parser/parser.yy"
                { (yyval.is_volatile) = true; }
#line 12898 "Parser/parser.cc"
    break;

  case 420: /* asm_operands_opt: %empty  */
#line 2066 "Parser/parser.yy"
                { (yyval.expr) = nullptr; }
#line 12904 "Parser/parser.cc"
    break;

  case 423: /* asm_operands_list: asm_operands_list ',' asm_operand  */
#line 2073 "Parser/parser.yy"
                { (yyval.expr) = (yyvsp[-2].expr)->set_last( (yyvsp[0].expr) ); }
#line 12910 "Parser/parser.cc"
    break;

  case 424: /* asm_operand: string_literal '(' constant_expression ')'  */
#line 2078 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( new ast::AsmExpr( (yyloc), "", maybeMoveBuild( (yyvsp[-3].expr) ), maybeMoveBuild( (yyvsp[-1].expr) ) ) ); }
#line 12916 "Parser/parser.cc"
    break;

  case 425: /* asm_operand: '[' IDENTIFIER ']' string_literal '(' constant_expression ')'  */
#line 2080 "Parser/parser.yy"
                {
			(yyval.expr) = new ExpressionNode( new ast::AsmExpr( (yyloc), *(yyvsp[-5].tok).str, maybeMoveBuild( (yyvsp[-3].expr) ), maybeMoveBuild( (yyvsp[-1].expr) ) ) );
			delete (yyvsp[-5].tok).str;
		}
#line 12925 "Parser/parser.cc"
    break;

  case 426: /* asm_clobbers_list_opt: %empty  */
#line 2088 "Parser/parser.yy"
                { (yyval.expr) = nullptr; }
#line 12931 "Parser/parser.cc"
    break;

  case 427: /* asm_clobbers_list_opt: string_literal  */
#line 2090 "Parser/parser.yy"
                { (yyval.expr) = (yyvsp[0].expr); }
#line 12937 "Parser/parser.cc"
    break;

  case 428: /* asm_clobbers_list_opt: asm_clobbers_list_opt ',' string_literal  */
#line 2092 "Parser/parser.yy"
                { (yyval.expr) = (yyvsp[-2].expr)->set_last( (yyvsp[0].expr) ); }
#line 12943 "Parser/parser.cc"
    break;

  case 429: /* asm_label_list: identifier_or_type_name  */
#line 2097 "Parser/parser.yy"
                { (yyval.labels) = new LabelNode(); (yyval.labels)->labels.emplace_back( (yyloc), *(yyvsp[0].tok) ); delete (yyvsp[0].tok); }
#line 12949 "Parser/parser.cc"
    break;

  case 430: /* asm_label_list: asm_label_list ',' identifier_or_type_name  */
#line 2099 "Parser/parser.yy"
                { (yyval.labels) = (yyvsp[-2].labels); (yyvsp[-2].labels)->labels.emplace_back( (yyloc), *(yyvsp[0].tok) ); delete (yyvsp[0].tok); }
#line 12955 "Parser/parser.cc"
    break;

  case 431: /* declaration_list_opt: %empty  */
#line 2106 "Parser/parser.yy"
                { (yyval.decl) = nullptr; }
#line 12961 "Parser/parser.cc"
    break;

  case 433: /* declaration_list: attribute_list_opt declaration  */
#line 2112 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addQualifiers( (yyvsp[-1].decl) ); }
#line 12967 "Parser/parser.cc"
    break;

  case 434: /* declaration_list: declaration_list declaration  */
#line 2114 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl)->set_last( (yyvsp[0].decl) ); }
#line 12973 "Parser/parser.cc"
    break;

  case 435: /* KR_parameter_list_opt: %empty  */
#line 2119 "Parser/parser.yy"
                { (yyval.decl) = nullptr; }
#line 12979 "Parser/parser.cc"
    break;

  case 437: /* KR_parameter_list: c_declaration ';'  */
#line 2125 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl); }
#line 12985 "Parser/parser.cc"
    break;

  case 438: /* KR_parameter_list: KR_parameter_list c_declaration ';'  */
#line 2127 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-2].decl)->set_last( (yyvsp[-1].decl) ); }
#line 12991 "Parser/parser.cc"
    break;

  case 445: /* declaration: c_declaration ';'  */
#line 2147 "Parser/parser.yy"
                { (yyval.decl) = setExtent( (yyvsp[-1].decl), (yyloc) ); }
#line 12997 "Parser/parser.cc"
    break;

  case 446: /* declaration: cfa_declaration ';'  */
#line 2149 "Parser/parser.yy"
                { (yyval.decl) = setExtent( (yyvsp[-1].decl), (yyloc) ); }
#line 13003 "Parser/parser.cc"
    break;

  case 448: /* static_assert: STATICASSERT '(' constant_expression ',' string_literal ')'  */
#line 2155 "Parser/parser.yy"
                { (yyval.decl) = DeclarationNode::newStaticAssert( (yyvsp[-3].expr), maybeMoveBuild( (yyvsp[-1].expr) ) ); }
#line 13009 "Parser/parser.cc"
    break;

  case 449: /* static_assert: STATICASSERT '(' constant_expression ')'  */
#line 2157 "Parser/parser.yy"
                { (yyval.decl) = DeclarationNode::newStaticAssert( (yyvsp[-1].expr), build_constantStr( (yyloc), *new string( "\"\"" ) ) ); }
#line 13015 "Parser/parser.cc"
    break;

  case 453: /* cfa_declaration: type_declaring_list  */
#line 2175 "Parser/parser.yy"
                { SemanticError( (yyloc), "otype declaration is currently unimplemented." ); (yyval.decl) = nullptr; }
#line 13021 "Parser/parser.cc"
    break;

  case 455: /* cfa_variable_declaration: cfa_variable_specifier initializer_opt  */
#line 2181 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl)->addInitializer( (yyvsp[0].init) ); }
#line 13027 "Parser/parser.cc"
    break;

  case 456: /* cfa_variable_declaration: declaration_qualifier_list cfa_variable_specifier initializer_opt  */
#line 2185 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl)->addQualifiers( (yyvsp[-2].decl) )->addInitializer( (yyvsp[0].init) ); }
#line 13033 "Parser/parser.cc"
    break;

  case 457: /* cfa_variable_declaration: cfa_variable_declaration pop ',' push identifier_or_type_name initializer_opt  */
#line 2187 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-5].decl)->set_last( setNameLoc( (yyvsp[-5].decl)->cloneType( (yyvsp[-1].tok) ), (yylsp[-1]) )->addInitializer( (yyvsp[0].init) ) ); }
#line 13039 "Parser/parser.cc"
    break;

  case 458: /* cfa_variable_specifier: cfa_abstract_declarator_no_tuple identifier_or_type_name asm_name_opt  */
#line 2194 "Parser/parser.yy"
                { (yyval.decl) = setNameLoc( (yyvsp[-2].decl)->addName( (yyvsp[-1].tok) ), (yylsp[-1]) )->addAsmName( (yyvsp[0].decl) ); }
#line 13045 "Parser/parser.cc"
    break;

  case 459: /* cfa_variable_specifier: cfa_abstract_tuple identifier_or_type_name asm_name_opt  */
#line 2196 "Parser/parser.yy"
                { (yyval.decl) = setNameLoc( (yyvsp[-2].decl)->addName( (yyvsp[-1].tok) ), (yylsp[-1]) )->addAsmName( (yyvsp[0].decl) ); }
#line 13051 "Parser/parser.cc"
    break;

  case 460: /* cfa_variable_specifier: multi_array_dimension cfa_abstract_tuple identifier_or_type_name asm_name_opt  */
#line 2198 "Parser/parser.yy"
                { (yyval.decl) = setNameLoc( (yyvsp[-2].decl)->addNewArray( (yyvsp[-3].decl) )->addName( (yyvsp[-1].tok) ), (yylsp[-1]) )->addAsmName( (yyvsp[0].decl) ); }
#line 13057 "Parser/parser.cc"
    break;

  case 461: /* cfa_variable_specifier: multi_array_dimension type_qualifier_list cfa_abstract_tuple identifier_or_type_name asm_name_opt  */
#line 2200 "Parser/parser.yy"
                { (yyval.decl) = setNameLoc( (yyvsp[-2].decl)->addNewArray( (yyvsp[-4].decl) )->addQualifiers( (yyvsp[-3].decl) )->addName( (yyvsp[-1].tok) ), (yylsp[-1]) )->addAsmName( (yyvsp[0].decl) ); }
#line 13063 "Parser/parser.cc"
    break;

  case 462: /* cfa_variable_specifier: cfa_function_return asm_name_opt  */
#line 2208 "Parser/parser.yy"
                { SemanticError( (yyloc), "tuple-element declarations is currently unimplemented." ); (yyval.decl) = nullptr; }
#line 13069 "Parser/parser.cc"
    break;

  case 463: /* cfa_variable_specifier: type_qualifier_list cfa_function_return asm_name_opt  */
#line 2210 "Parser/parser.yy"
                { SemanticError( (yyloc), "tuple variable declaration is currently unimplemented." ); (yyval.decl) = nullptr; }
#line 13075 "Parser/parser.cc"
    break;

  case 465: /* cfa_function_declaration: type_qualifier_list cfa_function_specifier  */
#line 2216 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addQualifiers( (yyvsp[-1].decl) ); }
#line 13081 "Parser/parser.cc"
    break;

  case 466: /* cfa_function_declaration: declaration_qualifier_list cfa_function_specifier  */
#line 2218 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addQualifiers( (yyvsp[-1].decl) ); }
#line 13087 "Parser/parser.cc"
    break;

  case 467: /* cfa_function_declaration: declaration_qualifier_list type_qualifier_list cfa_function_specifier  */
#line 2220 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addQualifiers( (yyvsp[-2].decl) )->addQualifiers( (yyvsp[-1].decl) ); }
#line 13093 "Parser/parser.cc"
    break;

  case 468: /* cfa_function_declaration: cfa_function_declaration ',' identifier_or_type_name '(' push cfa_parameter_list_ellipsis_opt pop ')'  */
#line 2222 "Parser/parser.yy"
                {
			// Append the return type at the start (left-hand-side) to each identifier in the list.
			DeclarationNode * ret = new DeclarationNode;
			ret->type = maybeCopy( (yyvsp[-7].decl)->type->base );
			(yyval.decl) = (yyvsp[-7].decl)->set_last( setNameLoc( DeclarationNode::newFunction( (yyvsp[-5].tok), ret, (yyvsp[-2].decl), nullptr ), (yylsp[-5]) ) );
		}
#line 13104 "Parser/parser.cc"
    break;

  case 469: /* cfa_function_specifier: '[' ']' identifier '(' push cfa_parameter_list_ellipsis_opt pop ')' attribute_list_opt  */
#line 2232 "Parser/parser.yy"
                { (yyval.decl) = setNameLoc( DeclarationNode::newFunction( (yyvsp[-6].tok),  DeclarationNode::newTuple( nullptr ), (yyvsp[-3].decl), nullptr ), (yylsp[-6]) )->addQualifiers( (yyvsp[0].decl) ); }
#line 13110 "Parser/parser.cc"
    break;

  case 470: /* cfa_function_specifier: '[' ']' TYPEDEFname '(' push cfa_parameter_list_ellipsis_opt pop ')' attribute_list_opt  */
#line 2234 "Parser/parser.yy"
                { (yyval.decl) = setNameLoc( DeclarationNode::newFunction( (yyvsp[-6].tok),  DeclarationNode::newTuple( nullptr ), (yyvsp[-3].decl), nullptr ), (yylsp[-6]) )->addQualifiers( (yyvsp[0].decl) ); }
#line 13116 "Parser/parser.cc"
    break;

  case 471: /* cfa_function_specifier: cfa_abstract_tuple identifier_or_type_name '(' push cfa_parameter_list_ellipsis_opt pop ')' attribute_list_opt  */
#line 2247 "Parser/parser.yy"
                { (yyval.decl) = setNameLoc( DeclarationNode::newFunction( (yyvsp[-6].tok), (yyvsp[-7].decl), (yyvsp[-3].decl), nullptr ), (yylsp[-6]) )->addQualifiers( (yyvsp[0].decl) ); }
#line 13122 "Parser/parser.cc"
    break;

  case 472: /* cfa_function_specifier: cfa_function_return identifier_or_type_name '(' push cfa_parameter_list_ellipsis_opt pop ')' attribute_list_opt  */
#line 2249 "Parser/parser.yy"
                { (yyval.decl) = setNameLoc( DeclarationNode::newFunction( (yyvsp[-6].tok), (yyvsp[-7].decl), (yyvsp[-3].decl), nullptr ), (yylsp[-6]) )->addQualifiers( (yyvsp[0].decl) ); }
#line 13128 "Parser/parser.cc"
    break;

  case 473: /* cfa_function_return: '[' cfa_parameter_list ']'  */
#line 2254 "Parser/parser.yy"
                { (yyval.decl) = DeclarationNode::newTuple( (yyvsp[-1].decl) ); }
#line 13134 "Parser/parser.cc"
    break;

  case 474: /* cfa_function_return: '[' cfa_parameter_list ',' cfa_abstract_parameter_list ']'  */
#line 2257 "Parser/parser.yy"
                { (yyval.decl) = DeclarationNode::newTuple( (yyvsp[-3].decl)->set_last( (yyvsp[-1].decl) ) ); }
#line 13140 "Parser/parser.cc"
    break;

  case 475: /* cfa_typedef_declaration: TYPEDEF attribute_list_opt cfa_variable_specifier  */
#line 2262 "Parser/parser.yy"
                {
			typedefTable.addToEnclosingScope( *(yyvsp[0].decl)->name, TYPEDEFname, "cfa_typedef_declaration 1" );
			(yyval.decl) = (yyvsp[0].decl)->addTypedef()->addQualifiers( (yyvsp[-1].decl) );
		}
#line 13149 "Parser/parser.cc"
    break;

  case 476: /* cfa_typedef_declaration: TYPEDEF attribute_list_opt cfa_function_specifier  */
#line 2267 "Parser/parser.yy"
                {
			typedefTable.addToEnclosingScope( *(yyvsp[0].decl)->name, TYPEDEFname, "cfa_typedef_declaration 2" );
			(yyval.decl) = (yyvsp[0].decl)->addTypedef()->addQualifiers( (yyvsp[-1].decl) );
		}
#line 13158 "Parser/parser.cc"
    break;

  case 477: /* cfa_typedef_declaration: cfa_typedef_declaration ',' attribute_list_opt identifier  */
#line 2272 "Parser/parser.yy"
                {
			typedefTable.addToEnclosingScope( *(yyvsp[0].tok), TYPEDEFname, "cfa_typedef_declaration 3" );
			(yyval.decl) = (yyvsp[-3].decl)->set_last( setNameLoc( (yyvsp[-3].decl)->cloneType( (yyvsp[0].tok) ), (yylsp[0]) )->addQualifiers( (yyvsp[-1].decl) ) );
		}
#line 13167 "Parser/parser.cc"
    break;

  case 478: /* typedef_declaration: TYPEDEF attribute_list_opt type_specifier declarator  */
#line 2283 "Parser/parser.yy"
                {
			typedefTable.addToEnclosingScope( *(yyvsp[0].decl)->name, TYPEDEFname, "typedef_declaration 1" );
			if ( (yyvsp[-1].decl)->type->forall || ((yyvsp[-1].decl)->type->kind == TypeData::Aggregate && (yyvsp[-1].decl)->type->aggregate.params) ) {
				SemanticError( (yyloc), "forall qualifier in typedef is currently unimplemented." ); (yyval.decl) = nullptr;
			} else (yyval.decl) = (yyvsp[0].decl)->addType( (yyvsp[-1].decl) )->addTypedef()->addQualifiers( (yyvsp[-2].decl) ); // watchout frees $3 and $4
		}
#line 13178 "Parser/parser.cc"
    break;

  case 479: /* typedef_declaration: typedef_declaration ',' attribute_list_opt declarator  */
#line 2290 "Parser/parser.yy"
                {
			typedefTable.addToEnclosingScope( *(yyvsp[0].decl)->name, TYPEDEFname, "typedef_declaration 2" );
			(yyval.decl) = (yyvsp[-3].decl)->set_last( (yyvsp[-3].decl)->cloneBaseType( (yyvsp[0].decl) )->addTypedef()->addQualifiers( (yyvsp[-1].decl) ) );
		}
#line 13187 "Parser/parser.cc"
    break;

  case 480: /* typedef_declaration: type_qualifier_list TYPEDEF type_specifier declarator  */
#line 2295 "Parser/parser.yy"
                { SemanticError( (yyloc), "Type qualifiers/specifiers before TYPEDEF is deprecated, move after TYPEDEF." ); (yyval.decl) = nullptr; }
#line 13193 "Parser/parser.cc"
    break;

  case 481: /* typedef_declaration: type_specifier TYPEDEF declarator  */
#line 2297 "Parser/parser.yy"
                { SemanticError( (yyloc), "Type qualifiers/specifiers before TYPEDEF is deprecated, move after TYPEDEF." ); (yyval.decl) = nullptr; }
#line 13199 "Parser/parser.cc"
    break;

  case 482: /* typedef_declaration: type_specifier TYPEDEF type_qualifier_list declarator  */
#line 2299 "Parser/parser.yy"
                { SemanticError( (yyloc), "Type qualifiers/specifiers before TYPEDEF is deprecated, move after TYPEDEF." ); (yyval.decl) = nullptr; }
#line 13205 "Parser/parser.cc"
    break;

  case 483: /* typedef_expression: TYPEDEF identifier '=' assignment_expression  */
#line 2305 "Parser/parser.yy"
                { SemanticError( (yyloc), "TYPEDEF expression is deprecated, use typeof(...) instead." ); (yyval.decl) = nullptr; }
#line 13211 "Parser/parser.cc"
    break;

  case 484: /* typedef_expression: typedef_expression ',' identifier '=' assignment_expression  */
#line 2307 "Parser/parser.yy"
                { SemanticError( (yyloc), "TYPEDEF expression is deprecated, use typeof(...) instead." ); (yyval.decl) = nullptr; }
#line 13217 "Parser/parser.cc"
    break;

  case 485: /* c_declaration: declaration_specifier declaring_list  */
#line 2312 "Parser/parser.yy"
                { (yyval.decl) = distTypeSpec( (yyvsp[-1].decl), (yyvsp[0].decl) ); }
#line 13223 "Parser/parser.cc"
    break;

  case 488: /* c_declaration: sue_declaration_specifier  */
#line 2316 "Parser/parser.yy"
                {
			assert( (yyvsp[0].decl)->type );
			if ( (yyvsp[0].decl)->type->qualifiers.any() ) {			// CV qualifiers ?
				SemanticError( (yyloc), "illegal syntax, useless type qualifier(s) in empty declaration." ); (yyval.decl) = nullptr;
			}
			// enums are never empty declarations because there must have at least one enumeration.
			if ( (yyvsp[0].decl)->type->kind == TypeData::AggregateInst && (yyvsp[0].decl)->storageClasses.any() ) { // storage class ?
				SemanticError( (yyloc), "illegal syntax, useless storage qualifier(s) in empty aggregate declaration." ); (yyval.decl) = nullptr;
			}
		}
#line 13238 "Parser/parser.cc"
    break;

  case 489: /* declaring_list: variable_declarator asm_name_opt initializer_opt  */
#line 2332 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-2].decl)->addAsmName( (yyvsp[-1].decl) )->addInitializer( (yyvsp[0].init) ); }
#line 13244 "Parser/parser.cc"
    break;

  case 490: /* declaring_list: variable_type_redeclarator asm_name_opt initializer_opt  */
#line 2334 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-2].decl)->addAsmName( (yyvsp[-1].decl) )->addInitializer( (yyvsp[0].init) ); }
#line 13250 "Parser/parser.cc"
    break;

  case 491: /* declaring_list: general_function_declarator asm_name_opt  */
#line 2337 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl)->addAsmName( (yyvsp[0].decl) )->addInitializer( nullptr ); }
#line 13256 "Parser/parser.cc"
    break;

  case 492: /* declaring_list: general_function_declarator asm_name_opt '=' VOID  */
#line 2339 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-3].decl)->addAsmName( (yyvsp[-2].decl) )->addInitializer( new InitializerNode( true ) ); }
#line 13262 "Parser/parser.cc"
    break;

  case 493: /* declaring_list: declaring_list ',' attribute_list_opt declarator asm_name_opt initializer_opt  */
#line 2342 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-5].decl)->set_last( (yyvsp[-2].decl)->addQualifiers( (yyvsp[-3].decl) )->addAsmName( (yyvsp[-1].decl) )->addInitializer( (yyvsp[0].init) ) ); }
#line 13268 "Parser/parser.cc"
    break;

  case 499: /* declaration_specifier: sue_declaration_specifier invalid_types  */
#line 2355 "Parser/parser.yy"
                {
			SemanticError( (yyloc), "illegal syntax, expecting ';' at end of \"%s\" declaration.",
						   ast::AggregateDecl::aggrString( (yyvsp[-1].decl)->type->aggregate.kind ) );
			(yyval.decl) = nullptr;
		}
#line 13278 "Parser/parser.cc"
    break;

  case 512: /* type_qualifier_list_opt: %empty  */
#line 2398 "Parser/parser.yy"
                { (yyval.decl) = nullptr; }
#line 13284 "Parser/parser.cc"
    break;

  case 514: /* type_qualifier_list: type_qualifier attribute_list_opt  */
#line 2409 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl)->addQualifiers( (yyvsp[0].decl) ); }
#line 13290 "Parser/parser.cc"
    break;

  case 515: /* type_qualifier_list: type_qualifier_list type_qualifier attribute_list_opt  */
#line 2411 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-2].decl)->addQualifiers( (yyvsp[-1].decl) )->addQualifiers( (yyvsp[0].decl) ); }
#line 13296 "Parser/parser.cc"
    break;

  case 516: /* type_qualifier: type_qualifier_name  */
#line 2416 "Parser/parser.yy"
                { (yyval.decl) = DeclarationNode::newFromTypeData( (yyvsp[0].type) ); }
#line 13302 "Parser/parser.cc"
    break;

  case 517: /* type_qualifier_name: CONST  */
#line 2421 "Parser/parser.yy"
                { (yyval.type) = build_type_qualifier( ast::CV::Const ); }
#line 13308 "Parser/parser.cc"
    break;

  case 518: /* type_qualifier_name: RESTRICT  */
#line 2423 "Parser/parser.yy"
                { (yyval.type) = build_type_qualifier( ast::CV::Restrict ); }
#line 13314 "Parser/parser.cc"
    break;

  case 519: /* type_qualifier_name: VOLATILE  */
#line 2425 "Parser/parser.yy"
                { (yyval.type) = build_type_qualifier( ast::CV::Volatile ); }
#line 13320 "Parser/parser.cc"
    break;

  case 520: /* type_qualifier_name: ATOMIC  */
#line 2427 "Parser/parser.yy"
                { (yyval.type) = build_type_qualifier( ast::CV::Atomic ); }
#line 13326 "Parser/parser.cc"
    break;

  case 521: /* type_qualifier_name: forall  */
#line 2434 "Parser/parser.yy"
                { (yyval.type) = build_forall( (yyvsp[0].decl) ); }
#line 13332 "Parser/parser.cc"
    break;

  case 522: /* forall: FORALL '(' type_parameter_list ')'  */
#line 2439 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl); }
#line 13338 "Parser/parser.cc"
    break;

  case 524: /* declaration_qualifier_list: type_qualifier_list storage_class_list  */
#line 2445 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl)->addQualifiers( (yyvsp[0].decl) ); }
#line 13344 "Parser/parser.cc"
    break;

  case 525: /* declaration_qualifier_list: declaration_qualifier_list type_qualifier_list storage_class_list  */
#line 2447 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-2].decl)->addQualifiers( (yyvsp[-1].decl) )->addQualifiers( (yyvsp[0].decl) ); }
#line 13350 "Parser/parser.cc"
    break;

  case 526: /* storage_class_list: storage_class attribute_list_opt  */
#line 2457 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl)->addQualifiers( (yyvsp[0].decl) ); }
#line 13356 "Parser/parser.cc"
    break;

  case 527: /* storage_class_list: storage_class_list storage_class attribute_list_opt  */
#line 2459 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-2].decl)->addQualifiers( (yyvsp[-1].decl) )->addQualifiers( (yyvsp[0].decl) ); }
#line 13362 "Parser/parser.cc"
    break;

  case 528: /* storage_class: EXTERN  */
#line 2464 "Parser/parser.yy"
                { (yyval.decl) = DeclarationNode::newStorageClass( ast::Storage::Extern ); }
#line 13368 "Parser/parser.cc"
    break;

  case 529: /* storage_class: STATIC  */
#line 2466 "Parser/parser.yy"
                { (yyval.decl) = DeclarationNode::newStorageClass( ast::Storage::Static ); }
#line 13374 "Parser/parser.cc"
    break;

  case 530: /* storage_class: AUTO  */
#line 2468 "Parser/parser.yy"
                { (yyval.decl) = DeclarationNode::newStorageClass( ast::Storage::Auto ); }
#line 13380 "Parser/parser.cc"
    break;

  case 531: /* storage_class: REGISTER  */
#line 2470 "Parser/parser.yy"
                { (yyval.decl) = DeclarationNode::newStorageClass( ast::Storage::Register ); }
#line 13386 "Parser/parser.cc"
    break;

  case 532: /* storage_class: THREADLOCALGCC  */
#line 2472 "Parser/parser.yy"
                { (yyval.decl) = DeclarationNode::newStorageClass( ast::Storage::ThreadLocalGcc ); }
#line 13392 "Parser/parser.cc"
    break;

  case 533: /* storage_class: THREADLOCALC11  */
#line 2474 "Parser/parser.yy"
                { (yyval.decl) = DeclarationNode::newStorageClass( ast::Storage::ThreadLocalC11 ); }
#line 13398 "Parser/parser.cc"
    break;

  case 534: /* storage_class: INLINE  */
#line 2477 "Parser/parser.yy"
                { (yyval.decl) = DeclarationNode::newFuncSpecifier( ast::Function::Inline ); }
#line 13404 "Parser/parser.cc"
    break;

  case 535: /* storage_class: FORTRAN  */
#line 2479 "Parser/parser.yy"
                { (yyval.decl) = DeclarationNode::newFuncSpecifier( ast::Function::Fortran ); }
#line 13410 "Parser/parser.cc"
    break;

  case 536: /* storage_class: NORETURN  */
#line 2481 "Parser/parser.yy"
                { (yyval.decl) = DeclarationNode::newFuncSpecifier( ast::Function::Noreturn ); }
#line 13416 "Parser/parser.cc"
    break;

  case 537: /* basic_type_name: basic_type_name_type  */
#line 2486 "Parser/parser.yy"
                { (yyval.decl) = DeclarationNode::newFromTypeData( (yyvsp[0].type) ); }
#line 13422 "Parser/parser.cc"
    break;

  case 538: /* basic_type_name_type: VOID  */
#line 2492 "Parser/parser.yy"
                { (yyval.type) = build_basic_type( TypeData::Void ); }
#line 13428 "Parser/parser.cc"
    break;

  case 539: /* basic_type_name_type: BOOL  */
#line 2494 "Parser/parser.yy"
                { (yyval.type) = build_basic_type( TypeData::Bool ); }
#line 13434 "Parser/parser.cc"
    break;

  case 540: /* basic_type_name_type: CHAR  */
#line 2496 "Parser/parser.yy"
                { (yyval.type) = build_basic_type( TypeData::Char ); }
#line 13440 "Parser/parser.cc"
    break;

  case 541: /* basic_type_name_type: INT  */
#line 2498 "Parser/parser.yy"
                { (yyval.type) = build_basic_type( TypeData::Int ); }
#line 13446 "Parser/parser.cc"
    break;

  case 542: /* basic_type_name_type: INT128  */
#line 2500 "Parser/parser.yy"
                { (yyval.type) = build_basic_type( TypeData::Int128 ); }
#line 13452 "Parser/parser.cc"
    break;

  case 543: /* basic_type_name_type: UINT128  */
#line 2502 "Parser/parser.yy"
                { (yyval.type) = addType( build_basic_type( TypeData::Int128 ), build_signedness( TypeData::Unsigned ) ); }
#line 13458 "Parser/parser.cc"
    break;

  case 544: /* basic_type_name_type: FLOAT  */
#line 2504 "Parser/parser.yy"
                { (yyval.type) = build_basic_type( TypeData::Float ); }
#line 13464 "Parser/parser.cc"
    break;

  case 545: /* basic_type_name_type: DOUBLE  */
#line 2506 "Parser/parser.yy"
                { (yyval.type) = build_basic_type( TypeData::Double ); }
#line 13470 "Parser/parser.cc"
    break;

  case 546: /* basic_type_name_type: FLOAT80  */
#line 2508 "Parser/parser.yy"
                { (yyval.type) = build_basic_type( TypeData::Float80 ); }
#line 13476 "Parser/parser.cc"
    break;

  case 547: /* basic_type_name_type: uuFLOAT128  */
#line 2510 "Parser/parser.yy"
                { (yyval.type) = build_basic_type( TypeData::uuFloat128 ); }
#line 13482 "Parser/parser.cc"
    break;

  case 548: /* basic_type_name_type: FLOAT16  */
#line 2512 "Parser/parser.yy"
                { (yyval.type) = build_basic_type( TypeData::Float16 ); }
#line 13488 "Parser/parser.cc"
    break;

  case 549: /* basic_type_name_type: FLOAT32  */
#line 2514 "Parser/parser.yy"
                { (yyval.type) = build_basic_type( TypeData::Float32 ); }
#line 13494 "Parser/parser.cc"
    break;

  case 550: /* basic_type_name_type: FLOAT32X  */
#line 2516 "Parser/parser.yy"
                { (yyval.type) = build_basic_type( TypeData::Float32x ); }
#line 13500 "Parser/parser.cc"
    break;

  case 551: /* basic_type_name_type: FLOAT64  */
#line 2518 "Parser/parser.yy"
                { (yyval.type) = build_basic_type( TypeData::Float64 ); }
#line 13506 "Parser/parser.cc"
    break;

  case 552: /* basic_type_name_type: FLOAT64X  */
#line 2520 "Parser/parser.yy"
                { (yyval.type) = build_basic_type( TypeData::Float64x ); }
#line 13512 "Parser/parser.cc"
    break;

  case 553: /* basic_type_name_type: FLOAT128  */
#line 2522 "Parser/parser.yy"
                { (yyval.type) = build_basic_type( TypeData::Float128 ); }
#line 13518 "Parser/parser.cc"
    break;

  case 554: /* basic_type_name_type: FLOAT128X  */
#line 2525 "Parser/parser.yy"
                { (yyval.type) = build_basic_type( TypeData::Float128x ); }
#line 13524 "Parser/parser.cc"
    break;

  case 555: /* basic_type_name_type: FLOAT32X4  */
#line 2527 "Parser/parser.yy"
                { (yyval.type) = build_basic_type( TypeData::Float32x4 ); }
#line 13530 "Parser/parser.cc"
    break;

  case 556: /* basic_type_name_type: FLOAT64X2  */
#line 2529 "Parser/parser.yy"
                { (yyval.type) = build_basic_type( TypeData::Float64x2 ); }
#line 13536 "Parser/parser.cc"
    break;

  case 557: /* basic_type_name_type: SVFLOAT32  */
#line 2531 "Parser/parser.yy"
                { (yyval.type) = build_basic_type( TypeData::Svfloat32 ); }
#line 13542 "Parser/parser.cc"
    break;

  case 558: /* basic_type_name_type: SVFLOAT64  */
#line 2533 "Parser/parser.yy"
                { (yyval.type) = build_basic_type( TypeData::Svfloat64 ); }
#line 13548 "Parser/parser.cc"
    break;

  case 559: /* basic_type_name_type: SVBOOL  */
#line 2535 "Parser/parser.yy"
                { (yyval.type) = build_basic_type( TypeData::Svbool ); }
#line 13554 "Parser/parser.cc"
    break;

  case 560: /* basic_type_name_type: DECIMAL32  */
#line 2537 "Parser/parser.yy"
                { SemanticError( (yyloc), "_Decimal32 is currently unimplemented." ); (yyval.type) = nullptr; }
#line 13560 "Parser/parser.cc"
    break;

  case 561: /* basic_type_name_type: DECIMAL64  */
#line 2539 "Parser/parser.yy"
                { SemanticError( (yyloc), "_Decimal64 is currently unimplemented." ); (yyval.type) = nullptr; }
#line 13566 "Parser/parser.cc"
    break;

  case 562: /* basic_type_name_type: DECIMAL128  */
#line 2541 "Parser/parser.yy"
                { SemanticError( (yyloc), "_Decimal128 is currently unimplemented." ); (yyval.type) = nullptr; }
#line 13572 "Parser/parser.cc"
    break;

  case 563: /* basic_type_name_type: COMPLEX  */
#line 2543 "Parser/parser.yy"
                { (yyval.type) = build_complex_type( TypeData::Complex ); }
#line 13578 "Parser/parser.cc"
    break;

  case 564: /* basic_type_name_type: IMAGINARY  */
#line 2545 "Parser/parser.yy"
                { (yyval.type) = build_complex_type( TypeData::Imaginary ); }
#line 13584 "Parser/parser.cc"
    break;

  case 565: /* basic_type_name_type: SIGNED  */
#line 2547 "Parser/parser.yy"
                { (yyval.type) = build_signedness( TypeData::Signed ); }
#line 13590 "Parser/parser.cc"
    break;

  case 566: /* basic_type_name_type: UNSIGNED  */
#line 2549 "Parser/parser.yy"
                { (yyval.type) = build_signedness( TypeData::Unsigned ); }
#line 13596 "Parser/parser.cc"
    break;

  case 567: /* basic_type_name_type: SHORT  */
#line 2551 "Parser/parser.yy"
                { (yyval.type) = build_length( TypeData::Short ); }
#line 13602 "Parser/parser.cc"
    break;

  case 568: /* basic_type_name_type: LONG  */
#line 2553 "Parser/parser.yy"
                { (yyval.type) = build_length( TypeData::Long ); }
#line 13608 "Parser/parser.cc"
    break;

  case 569: /* basic_type_name_type: VA_LIST  */
#line 2555 "Parser/parser.yy"
                { (yyval.type) = build_builtin_type( TypeData::Valist ); }
#line 13614 "Parser/parser.cc"
    break;

  case 570: /* basic_type_name_type: AUTO_TYPE  */
#line 2557 "Parser/parser.yy"
                { (yyval.type) = build_builtin_type( TypeData::AutoType ); }
#line 13620 "Parser/parser.cc"
    break;

  case 572: /* vtable_opt: %empty  */
#line 2563 "Parser/parser.yy"
                { (yyval.type) = nullptr; }
#line 13626 "Parser/parser.cc"
    break;

  case 574: /* vtable: VTABLE '(' type_name ')' default_opt  */
#line 2569 "Parser/parser.yy"
                { (yyval.type) = build_vtable_type( (yyvsp[-2].type) ); }
#line 13632 "Parser/parser.cc"
    break;

  case 575: /* default_opt: %empty  */
#line 2574 "Parser/parser.yy"
                { (yyval.type) = nullptr; }
#line 13638 "Parser/parser.cc"
    break;

  case 576: /* default_opt: DEFAULT  */
#line 2576 "Parser/parser.yy"
                { SemanticError( (yyloc), "vtable default is currently unimplemented." ); (yyval.type) = nullptr; }
#line 13644 "Parser/parser.cc"
    break;

  case 578: /* basic_declaration_specifier: declaration_qualifier_list basic_type_specifier  */
#line 2583 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addQualifiers( (yyvsp[-1].decl) ); }
#line 13650 "Parser/parser.cc"
    break;

  case 579: /* basic_declaration_specifier: basic_declaration_specifier storage_class attribute_list_opt  */
#line 2585 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-2].decl)->addQualifiers( (yyvsp[-1].decl) )->addQualifiers( (yyvsp[0].decl) ); }
#line 13656 "Parser/parser.cc"
    break;

  case 580: /* basic_declaration_specifier: basic_declaration_specifier storage_class type_qualifier_list  */
#line 2587 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-2].decl)->addQualifiers( (yyvsp[-1].decl) )->addQualifiers( (yyvsp[0].decl) ); }
#line 13662 "Parser/parser.cc"
    break;

  case 581: /* basic_declaration_specifier: basic_declaration_specifier storage_class basic_type_specifier  */
#line 2589 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addQualifiers( (yyvsp[-1].decl) )->addType( (yyvsp[-2].decl) ); }
#line 13668 "Parser/parser.cc"
    break;

  case 582: /* basic_type_specifier: direct_type attribute_list_opt  */
#line 2594 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl)->addQualifiers( (yyvsp[0].decl) ); }
#line 13674 "Parser/parser.cc"
    break;

  case 583: /* basic_type_specifier: type_qualifier_list_opt indirect_type attribute_list  */
#line 2597 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl)->addQualifiers( (yyvsp[-2].decl) )->addQualifiers( (yyvsp[0].decl) ); }
#line 13680 "Parser/parser.cc"
    break;

  case 584: /* basic_type_specifier: type_qualifier_list_opt indirect_type type_qualifier_list_opt  */
#line 2599 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl)->addQualifiers( (yyvsp[-2].decl) )->addQualifiers( (yyvsp[0].decl) ); }
#line 13686 "Parser/parser.cc"
    break;

  case 586: /* direct_type: type_qualifier_list basic_type_name  */
#line 2605 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addQualifiers( (yyvsp[-1].decl) ); }
#line 13692 "Parser/parser.cc"
    break;

  case 587: /* direct_type: direct_type type_qualifier  */
#line 2607 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl)->addQualifiers( (yyvsp[0].decl) ); }
#line 13698 "Parser/parser.cc"
    break;

  case 588: /* direct_type: direct_type basic_type_name  */
#line 2609 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl)->addType( (yyvsp[0].decl) ); }
#line 13704 "Parser/parser.cc"
    break;

  case 589: /* indirect_type: TYPEOF '(' type ')'  */
#line 2614 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl); }
#line 13710 "Parser/parser.cc"
    break;

  case 590: /* indirect_type: TYPEOF '(' comma_expression ')'  */
#line 2616 "Parser/parser.yy"
                { (yyval.decl) = DeclarationNode::newTypeof( (yyvsp[-1].expr) ); }
#line 13716 "Parser/parser.cc"
    break;

  case 591: /* indirect_type: BASETYPEOF '(' type ')'  */
#line 2618 "Parser/parser.yy"
                { (yyval.decl) = DeclarationNode::newTypeof( new ExpressionNode( new ast::TypeExpr( (yyloc), maybeMoveBuildType( (yyvsp[-1].decl) ) ) ), true ); }
#line 13722 "Parser/parser.cc"
    break;

  case 592: /* indirect_type: BASETYPEOF '(' comma_expression ')'  */
#line 2620 "Parser/parser.yy"
                { (yyval.decl) = DeclarationNode::newTypeof( (yyvsp[-1].expr), true ); }
#line 13728 "Parser/parser.cc"
    break;

  case 593: /* indirect_type: ZERO_T  */
#line 2622 "Parser/parser.yy"
                { (yyval.decl) = DeclarationNode::newFromTypeData( build_builtin_type( TypeData::Zero ) ); }
#line 13734 "Parser/parser.cc"
    break;

  case 594: /* indirect_type: ONE_T  */
#line 2624 "Parser/parser.yy"
                { (yyval.decl) = DeclarationNode::newFromTypeData( build_builtin_type( TypeData::One ) ); }
#line 13740 "Parser/parser.cc"
    break;

  case 596: /* sue_declaration_specifier: declaration_qualifier_list sue_type_specifier  */
#line 2630 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addQualifiers( (yyvsp[-1].decl) ); }
#line 13746 "Parser/parser.cc"
    break;

  case 597: /* sue_declaration_specifier: sue_declaration_specifier storage_class  */
#line 2632 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl)->addQualifiers( (yyvsp[0].decl) ); }
#line 13752 "Parser/parser.cc"
    break;

  case 598: /* sue_declaration_specifier: sue_declaration_specifier storage_class type_qualifier_list  */
#line 2634 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-2].decl)->addQualifiers( (yyvsp[-1].decl) )->addQualifiers( (yyvsp[0].decl) ); }
#line 13758 "Parser/parser.cc"
    break;

  case 600: /* $@1: %empty  */
#line 2640 "Parser/parser.yy"
                { if ( (yyvsp[0].decl)->type != nullptr && (yyvsp[0].decl)->type->forall ) forall = true; }
#line 13764 "Parser/parser.cc"
    break;

  case 601: /* sue_type_specifier: type_qualifier_list $@1 elaborated_type  */
#line 2642 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addQualifiers( (yyvsp[-2].decl) ); }
#line 13770 "Parser/parser.cc"
    break;

  case 602: /* sue_type_specifier: sue_type_specifier type_qualifier  */
#line 2644 "Parser/parser.yy"
                {
			if ( (yyvsp[0].decl)->type != nullptr && (yyvsp[0].decl)->type->forall ) forall = true; // remember generic type
			(yyval.decl) = (yyvsp[-1].decl)->addQualifiers( (yyvsp[0].decl) );
		}
#line 13779 "Parser/parser.cc"
    break;

  case 604: /* sue_declaration_specifier_nobody: declaration_qualifier_list sue_type_specifier_nobody  */
#line 2653 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addQualifiers( (yyvsp[-1].decl) ); }
#line 13785 "Parser/parser.cc"
    break;

  case 605: /* sue_declaration_specifier_nobody: sue_declaration_specifier_nobody storage_class  */
#line 2655 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl)->addQualifiers( (yyvsp[0].decl) ); }
#line 13791 "Parser/parser.cc"
    break;

  case 606: /* sue_declaration_specifier_nobody: sue_declaration_specifier_nobody storage_class type_qualifier_list  */
#line 2657 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-2].decl)->addQualifiers( (yyvsp[-1].decl) )->addQualifiers( (yyvsp[0].decl) ); }
#line 13797 "Parser/parser.cc"
    break;

  case 608: /* sue_type_specifier_nobody: type_qualifier_list elaborated_type_nobody  */
#line 2663 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addQualifiers( (yyvsp[-1].decl) ); }
#line 13803 "Parser/parser.cc"
    break;

  case 609: /* sue_type_specifier_nobody: sue_type_specifier_nobody type_qualifier  */
#line 2665 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl)->addQualifiers( (yyvsp[0].decl) ); }
#line 13809 "Parser/parser.cc"
    break;

  case 610: /* type_declaration_specifier: type_type_specifier attribute_list_opt  */
#line 2670 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl)->addQualifiers( (yyvsp[0].decl) ); }
#line 13815 "Parser/parser.cc"
    break;

  case 611: /* type_declaration_specifier: declaration_qualifier_list type_type_specifier attribute_list_opt  */
#line 2672 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl)->addQualifiers( (yyvsp[-2].decl) )->addQualifiers( (yyvsp[0].decl) ); }
#line 13821 "Parser/parser.cc"
    break;

  case 612: /* type_declaration_specifier: type_declaration_specifier storage_class attribute_list_opt  */
#line 2674 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-2].decl)->addQualifiers( (yyvsp[-1].decl) )->addQualifiers( (yyvsp[0].decl) ); }
#line 13827 "Parser/parser.cc"
    break;

  case 613: /* type_declaration_specifier: type_declaration_specifier storage_class type_qualifier_list  */
#line 2676 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-2].decl)->addQualifiers( (yyvsp[-1].decl) )->addQualifiers( (yyvsp[0].decl) ); }
#line 13833 "Parser/parser.cc"
    break;

  case 614: /* type_type_specifier: type_name  */
#line 2681 "Parser/parser.yy"
                { (yyval.decl) = DeclarationNode::newFromTypeData( (yyvsp[0].type) ); }
#line 13839 "Parser/parser.cc"
    break;

  case 615: /* type_type_specifier: type_qualifier_list type_name  */
#line 2683 "Parser/parser.yy"
                { (yyval.decl) = DeclarationNode::newFromTypeData( (yyvsp[0].type) )->addQualifiers( (yyvsp[-1].decl) ); }
#line 13845 "Parser/parser.cc"
    break;

  case 616: /* type_type_specifier: type_type_specifier type_qualifier  */
#line 2685 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl)->addQualifiers( (yyvsp[0].decl) ); }
#line 13851 "Parser/parser.cc"
    break;

  case 617: /* type_name: TYPEDEFname  */
#line 2690 "Parser/parser.yy"
                { (yyval.type) = setTypeNameLoc( build_typedef( (yyvsp[0].tok) ), (yylsp[0]) ); }
#line 13857 "Parser/parser.cc"
    break;

  case 618: /* type_name: '.' TYPEDEFname  */
#line 2692 "Parser/parser.yy"
                { (yyval.type) = build_qualified_type( build_global_scope(), setTypeNameLoc( build_typedef( (yyvsp[0].tok) ), (yylsp[0]) ) ); }
#line 13863 "Parser/parser.cc"
    break;

  case 619: /* type_name: type_name '.' TYPEDEFname  */
#line 2694 "Parser/parser.yy"
                { (yyval.type) = build_qualified_type( (yyvsp[-2].type), setTypeNameLoc( build_typedef( (yyvsp[0].tok) ), (yylsp[0]) ) ); }
#line 13869 "Parser/parser.cc"
    break;

  case 621: /* type_name: '.' typegen_name  */
#line 2697 "Parser/parser.yy"
                { (yyval.type) = build_qualified_type( build_global_scope(), (yyvsp[0].type) ); }
#line 13875 "Parser/parser.cc"
    break;

  case 622: /* type_name: type_name '.' typegen_name  */
#line 2699 "Parser/parser.yy"
                { (yyval.type) = build_qualified_type( (yyvsp[-2].type), (yyvsp[0].type) ); }
#line 13881 "Parser/parser.cc"
    break;

  case 623: /* typegen_name: TYPEGENname  */
#line 2704 "Parser/parser.yy"
                { (yyval.type) = setTypeNameLoc( build_type_gen( (yyvsp[0].tok), nullptr ), (yylsp[0]) ); }
#line 13887 "Parser/parser.cc"
    break;

  case 624: /* typegen_name: TYPEGENname '(' ')'  */
#line 2706 "Parser/parser.yy"
                { (yyval.type) = setTypeNameLoc( build_type_gen( (yyvsp[-2].tok), nullptr ), (yylsp[-2]) ); }
#line 13893 "Parser/parser.cc"
    break;

  case 625: /* typegen_name: TYPEGENname '(' type_list ')'  */
#line 2708 "Parser/parser.yy"
                { (yyval.type) = setTypeNameLoc( build_type_gen( (yyvsp[-3].tok), (yyvsp[-1].expr) ), (yylsp[-3]) ); }
#line 13899 "Parser/parser.cc"
    break;

  case 630: /* $@2: %empty  */
#line 2725 "Parser/parser.yy"
                { forall = false; }
#line 13905 "Parser/parser.cc"
    break;

  case 631: /* aggregate_type: aggregate_key attribute_list_opt $@2 '{' field_declaration_list_opt '}' type_parameters_opt attribute_list_opt  */
#line 2727 "Parser/parser.yy"
                { (yyval.decl) = setAggrLocs( DeclarationNode::newAggregate( (yyvsp[-7].aggKey), nullptr, (yyvsp[-1].expr), (yyvsp[-3].decl), true ), (yylsp[-7]), (yyloc), span( (yylsp[-4]), (yylsp[-2]) ) )->addQualifiers( (yyvsp[-6].decl) )->addQualifiers( (yyvsp[0].decl) ); }
#line 13911 "Parser/parser.cc"
    break;

  case 632: /* $@3: %empty  */
#line 2729 "Parser/parser.yy"
                {
			typedefTable.makeTypedef( *(yyvsp[-1].tok), forall || typedefTable.getEnclForall() ? TYPEGENname : TYPEDEFname, "aggregate_type: 1" );
			forall = false;								// reset
		}
#line 13920 "Parser/parser.cc"
    break;

  case 633: /* aggregate_type: aggregate_key attribute_list_opt identifier attribute_list_opt $@3 '{' field_declaration_list_opt '}' type_parameters_opt attribute_list_opt  */
#line 2734 "Parser/parser.yy"
                {
			(yyval.decl) = setAggrLocs( DeclarationNode::newAggregate( (yyvsp[-9].aggKey), (yyvsp[-7].tok), (yyvsp[-1].expr), (yyvsp[-3].decl), true ), (yylsp[-7]), (yyloc), span( (yylsp[-4]), (yylsp[-2]) ) )->addQualifiers( (yyvsp[-8].decl) )->addQualifiers( (yyvsp[-6].decl) )->addQualifiers( (yyvsp[0].decl) );
		}
#line 13928 "Parser/parser.cc"
    break;

  case 634: /* $@4: %empty  */
#line 2738 "Parser/parser.yy"
                {
			typedefTable.makeTypedef( *(yyvsp[-1].tok), forall || typedefTable.getEnclForall() ? TYPEGENname : TYPEDEFname, "aggregate_type: 2" );
			forall = false;								// reset
		}
#line 13937 "Parser/parser.cc"
    break;

  case 635: /* aggregate_type: aggregate_key attribute_list_opt TYPEDEFname attribute_list_opt $@4 '{' field_declaration_list_opt '}' type_parameters_opt attribute_list_opt  */
#line 2743 "Parser/parser.yy"
                {
			DeclarationNode::newFromTypeData( build_typedef( (yyvsp[-7].tok) ) );
			(yyval.decl) = setAggrLocs( DeclarationNode::newAggregate( (yyvsp[-9].aggKey), (yyvsp[-7].tok), (yyvsp[-1].expr), (yyvsp[-3].decl), true ), (yylsp[-7]), (yyloc), span( (yylsp[-4]), (yylsp[-2]) ) )->addQualifiers( (yyvsp[-8].decl) )->addQualifiers( (yyvsp[-6].decl) )->addQualifiers( (yyvsp[0].decl) );
		}
#line 13946 "Parser/parser.cc"
    break;

  case 636: /* $@5: %empty  */
#line 2748 "Parser/parser.yy"
                {
			typedefTable.makeTypedef( *(yyvsp[-1].tok), forall || typedefTable.getEnclForall() ? TYPEGENname : TYPEDEFname, "aggregate_type: 3" );
			forall = false;								// reset
		}
#line 13955 "Parser/parser.cc"
    break;

  case 637: /* aggregate_type: aggregate_key attribute_list_opt TYPEGENname attribute_list_opt $@5 '{' field_declaration_list_opt '}' type_parameters_opt attribute_list_opt  */
#line 2753 "Parser/parser.yy"
                {
			DeclarationNode::newFromTypeData( build_type_gen( (yyvsp[-7].tok), nullptr ) );
			(yyval.decl) = setAggrLocs( DeclarationNode::newAggregate( (yyvsp[-9].aggKey), (yyvsp[-7].tok), (yyvsp[-1].expr), (yyvsp[-3].decl), true ), (yylsp[-7]), (yyloc), span( (yylsp[-4]), (yylsp[-2]) ) )->addQualifiers( (yyvsp[-8].decl) )->addQualifiers( (yyvsp[0].decl) );
		}
#line 13964 "Parser/parser.cc"
    break;

  case 639: /* type_parameters_opt: %empty  */
#line 2762 "Parser/parser.yy"
                { (yyval.expr) = nullptr; }
#line 13970 "Parser/parser.cc"
    break;

  case 640: /* type_parameters_opt: '(' type_list ')'  */
#line 2764 "Parser/parser.yy"
                { (yyval.expr) = (yyvsp[-1].expr); }
#line 13976 "Parser/parser.cc"
    break;

  case 641: /* aggregate_type_nobody: aggregate_key attribute_list_opt identifier  */
#line 2769 "Parser/parser.yy"
                {
			typedefTable.makeTypedef( *(yyvsp[0].tok), forall || typedefTable.getEnclForall() ? TYPEGENname : TYPEDEFname, "aggregate_type_nobody" );
			forall = false;								// reset
			(yyval.decl) = setAggrLocs( DeclarationNode::newAggregate( (yyvsp[-2].aggKey), (yyvsp[0].tok), nullptr, nullptr, false ), (yylsp[0]), (yyloc), CodeLocation() )->addQualifiers( (yyvsp[-1].decl) );
		}
#line 13986 "Parser/parser.cc"
    break;

  case 642: /* aggregate_type_nobody: aggregate_key attribute_list_opt type_name  */
#line 2775 "Parser/parser.yy"
                {
			forall = false;								// reset
			// Create new generic declaration with same name as previous forward declaration, where the IDENTIFIER is
			// switched to a TYPEGENname. Link any generic arguments from typegen_name to new generic declaration and
			// delete newFromTypeGen.
			if ( (yyvsp[0].type)->kind == TypeData::SymbolicInst && ! (yyvsp[0].type)->symbolic.isTypedef ) {
				(yyval.decl) = DeclarationNode::newFromTypeData( setTypeNameLoc( (yyvsp[0].type), (yylsp[0]) ) )->addQualifiers( (yyvsp[-1].decl) );
			} else {
				(yyval.decl) = setAggrLocs( DeclarationNode::newAggregate( (yyvsp[-2].aggKey), (yyvsp[0].type)->symbolic.name, (yyvsp[0].type)->symbolic.actuals, nullptr, false ), (yylsp[0]), (yyloc), CodeLocation() )->addQualifiers( (yyvsp[-1].decl) );
				(yyvsp[0].type)->symbolic.name = nullptr;			// copied to $$
				(yyvsp[0].type)->symbolic.actuals = nullptr;
				delete (yyvsp[0].type);
			}
		}
#line 14005 "Parser/parser.cc"
    break;

  case 645: /* aggregate_data: STRUCT vtable_opt  */
#line 2798 "Parser/parser.yy"
                { (yyval.aggKey) = ast::AggregateDecl::Struct; }
#line 14011 "Parser/parser.cc"
    break;

  case 646: /* aggregate_data: UNION  */
#line 2800 "Parser/parser.yy"
                { (yyval.aggKey) = ast::AggregateDecl::Union; }
#line 14017 "Parser/parser.cc"
    break;

  case 647: /* aggregate_data: EXCEPTION  */
#line 2802 "Parser/parser.yy"
                { (yyval.aggKey) = ast::AggregateDecl::Exception; }
#line 14023 "Parser/parser.cc"
    break;

  case 648: /* aggregate_control: MONITOR  */
#line 2807 "Parser/parser.yy"
                { (yyval.aggKey) = ast::AggregateDecl::Monitor; }
#line 14029 "Parser/parser.cc"
    break;

  case 649: /* aggregate_control: MUTEX STRUCT  */
#line 2809 "Parser/parser.yy"
                { (yyval.aggKey) = ast::AggregateDecl::Monitor; }
#line 14035 "Parser/parser.cc"
    break;

  case 650: /* aggregate_control: GENERATOR  */
#line 2811 "Parser/parser.yy"
                { (yyval.aggKey) = ast::AggregateDecl::Generator; }
#line 14041 "Parser/parser.cc"
    break;

  case 651: /* aggregate_control: MUTEX GENERATOR  */
#line 2813 "Parser/parser.yy"
                {
			SemanticError( (yyloc), "monitor generator is currently unimplemented." );
			(yyval.aggKey) = ast::AggregateDecl::NoAggregate;
		}
#line 14050 "Parser/parser.cc"
    break;

  case 652: /* aggregate_control: COROUTINE  */
#line 2818 "Parser/parser.yy"
                { (yyval.aggKey) = ast::AggregateDecl::Coroutine; }
#line 14056 "Parser/parser.cc"
    break;

  case 653: /* aggregate_control: MUTEX COROUTINE  */
#line 2820 "Parser/parser.yy"
                {
			SemanticError( (yyloc), "monitor coroutine is currently unimplemented." );
			(yyval.aggKey) = ast::AggregateDecl::NoAggregate;
		}
#line 14065 "Parser/parser.cc"
    break;

  case 654: /* aggregate_control: THREAD  */
#line 2825 "Parser/parser.yy"
                { (yyval.aggKey) = ast::AggregateDecl::Thread; }
#line 14071 "Parser/parser.cc"
    break;

  case 655: /* aggregate_control: MUTEX THREAD  */
#line 2827 "Parser/parser.yy"
                {
			SemanticError( (yyloc), "monitor thread is currently unimplemented." );
			(yyval.aggKey) = ast::AggregateDecl::NoAggregate;
		}
#line 14080 "Parser/parser.cc"
    break;

  case 656: /* field_declaration_list_opt: %empty  */
#line 2835 "Parser/parser.yy"
                { (yyval.decl) = nullptr; }
#line 14086 "Parser/parser.cc"
    break;

  case 657: /* field_declaration_list_opt: field_declaration_list_opt attribute_list_opt field_declaration  */
#line 2837 "Parser/parser.yy"
                { distAttr( (yyvsp[-1].decl), (yyvsp[0].decl) ); (yyval.decl) = (yyvsp[-2].decl) ? (yyvsp[-2].decl)->set_last( (yyvsp[0].decl) ) : (yyvsp[0].decl); }
#line 14092 "Parser/parser.cc"
    break;

  case 658: /* field_declaration: type_specifier field_declaring_list_opt ';'  */
#line 2842 "Parser/parser.yy"
                { (yyval.decl) = setExtent( fieldDecl( (yyvsp[-2].decl), (yyvsp[-1].decl) ), (yyloc) ); }
#line 14098 "Parser/parser.cc"
    break;

  case 659: /* field_declaration: type_specifier field_declaring_list_opt '}'  */
#line 2844 "Parser/parser.yy"
                {
			SemanticError( (yyloc), "illegal syntax, expecting ';' at end of previous declaration." );
			(yyval.decl) = nullptr;
		}
#line 14107 "Parser/parser.cc"
    break;

  case 660: /* field_declaration: EXTENSION type_specifier field_declaring_list_opt ';'  */
#line 2849 "Parser/parser.yy"
                { (yyval.decl) = setExtent( fieldDecl( (yyvsp[-2].decl), (yyvsp[-1].decl) ), (yyloc) ); distExt( (yyval.decl) ); }
#line 14113 "Parser/parser.cc"
    break;

  case 661: /* field_declaration: STATIC type_specifier field_declaring_list_opt ';'  */
#line 2851 "Parser/parser.yy"
                { SemanticError( (yyloc), "STATIC aggregate field qualifier currently unimplemented." ); (yyval.decl) = nullptr; }
#line 14119 "Parser/parser.cc"
    break;

  case 662: /* field_declaration: INLINE attribute_list_opt type_specifier field_abstract_list_opt ';'  */
#line 2853 "Parser/parser.yy"
                {
			if ( ! (yyvsp[-1].decl) ) {								// field declarator ?
				(yyvsp[-1].decl) = DeclarationNode::newName( nullptr );
			} // if
			(yyvsp[-1].decl)->inLine = true;
			(yyval.decl) = distTypeSpec( (yyvsp[-2].decl), (yyvsp[-1].decl) );				// mark all fields in list
			distInl( (yyvsp[-1].decl) );
		}
#line 14132 "Parser/parser.cc"
    break;

  case 663: /* field_declaration: INLINE attribute_list_opt aggregate_control ';'  */
#line 2862 "Parser/parser.yy"
                { SemanticError( (yyloc), "INLINE aggregate control currently unimplemented." ); (yyval.decl) = nullptr; }
#line 14138 "Parser/parser.cc"
    break;

  case 665: /* field_declaration: cfa_field_declaring_list ';'  */
#line 2865 "Parser/parser.yy"
                { (yyval.decl) = setExtent( (yyvsp[-1].decl), (yyloc) ); }
#line 14144 "Parser/parser.cc"
    break;

  case 666: /* field_declaration: EXTENSION cfa_field_declaring_list ';'  */
#line 2867 "Parser/parser.yy"
                { distExt( (yyvsp[-1].decl) ); (yyval.decl) = (yyvsp[-1].decl); }
#line 14150 "Parser/parser.cc"
    break;

  case 667: /* field_declaration: INLINE attribute_list_opt cfa_field_abstract_list ';'  */
#line 2869 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl)->addQualifiers( (yyvsp[-2].decl) ); }
#line 14156 "Parser/parser.cc"
    break;

  case 670: /* field_declaring_list_opt: %empty  */
#line 2876 "Parser/parser.yy"
                { (yyval.decl) = nullptr; }
#line 14162 "Parser/parser.cc"
    break;

  case 673: /* field_declaring_list: field_declaring_list_opt ',' attribute_list_opt field_declarator  */
#line 2883 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-3].decl)->set_last( (yyvsp[0].decl)->addQualifiers( (yyvsp[-1].decl) ) ); }
#line 14168 "Parser/parser.cc"
    break;

  case 674: /* field_declarator: bit_subrange_size  */
#line 2888 "Parser/parser.yy"
                { (yyval.decl) = DeclarationNode::newBitfield( (yyvsp[0].expr) ); }
#line 14174 "Parser/parser.cc"
    break;

  case 675: /* field_declarator: variable_declarator bit_subrange_size_opt  */
#line 2891 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl)->addBitfield( (yyvsp[0].expr) ); }
#line 14180 "Parser/parser.cc"
    break;

  case 676: /* field_declarator: variable_type_redeclarator bit_subrange_size_opt  */
#line 2894 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl)->addBitfield( (yyvsp[0].expr) ); }
#line 14186 "Parser/parser.cc"
    break;

  case 677: /* field_declarator: function_type_redeclarator bit_subrange_size_opt  */
#line 2897 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl)->addBitfield( (yyvsp[0].expr) ); }
#line 14192 "Parser/parser.cc"
    break;

  case 678: /* field_abstract_list_opt: %empty  */
#line 2902 "Parser/parser.yy"
                { (yyval.decl) = nullptr; }
#line 14198 "Parser/parser.cc"
    break;

  case 680: /* field_abstract_list_opt: field_abstract_list_opt ',' attribute_list_opt field_abstract  */
#line 2905 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-3].decl)->set_last( (yyvsp[0].decl)->addQualifiers( (yyvsp[-1].decl) ) ); }
#line 14204 "Parser/parser.cc"
    break;

  case 682: /* cfa_field_declaring_list: cfa_abstract_declarator_tuple identifier_or_type_name  */
#line 2915 "Parser/parser.yy"
                { (yyval.decl) = setNameLoc( (yyvsp[-1].decl)->addName( (yyvsp[0].tok) ), (yylsp[0]) ); }
#line 14210 "Parser/parser.cc"
    break;

  case 683: /* cfa_field_declaring_list: cfa_field_declaring_list ',' identifier_or_type_name  */
#line 2917 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-2].decl)->set_last( setNameLoc( (yyvsp[-2].decl)->cloneType( (yyvsp[0].tok) ), (yylsp[0]) ) ); }
#line 14216 "Parser/parser.cc"
    break;

  case 685: /* cfa_field_abstract_list: cfa_field_abstract_list ','  */
#line 2924 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl)->set_last( (yyvsp[-1].decl)->cloneType( 0 ) ); }
#line 14222 "Parser/parser.cc"
    break;

  case 686: /* bit_subrange_size_opt: %empty  */
#line 2929 "Parser/parser.yy"
                { (yyval.expr) = nullptr; }
#line 14228 "Parser/parser.cc"
    break;

  case 688: /* bit_subrange_size: ':' assignment_expression  */
#line 2935 "Parser/parser.yy"
                { (yyval.expr) = (yyvsp[0].expr); }
#line 14234 "Parser/parser.cc"
    break;

  case 689: /* enum_type: ENUM attribute_list_opt hide_opt '{' enumerator_list comma_opt '}' attribute_list_opt  */
#line 2943 "Parser/parser.yy"
                {
			if ( (yyvsp[-5].enum_hiding) == EnumHiding::Hide ) {
				SemanticError( (yyloc), "illegal syntax, hiding ('!') the enumerator names of an anonymous enumeration means the names are inaccessible." ); (yyval.decl) = nullptr;
			} // if
			(yyval.decl) = setAggrLocs( DeclarationNode::newEnum( nullptr, (yyvsp[-3].decl), true, false ), (yylsp[-7]), (yyloc), span( (yylsp[-4]), (yylsp[-1]) ) )->addQualifiers( (yyvsp[-6].decl) )->addQualifiers( (yyvsp[0].decl) );
		}
#line 14245 "Parser/parser.cc"
    break;

  case 690: /* enum_type: ENUM enumerator_type attribute_list_opt hide_opt '{' enumerator_list comma_opt '}' attribute_list_opt  */
#line 2950 "Parser/parser.yy"
                {
			if ( (yyvsp[-7].decl) && ((yyvsp[-7].decl)->storageClasses.val != 0 || (yyvsp[-7].decl)->type->qualifiers.any()) ) {
				SemanticError( (yyloc), "illegal syntax, storage-class and CV qualifiers are not meaningful for enumeration constants, which are const." );
			}
			if ( (yyvsp[-5].enum_hiding) == EnumHiding::Hide ) {
				SemanticError( (yyloc), "illegal syntax, hiding ('!') the enumerator names of an anonymous enumeration means the names are inaccessible." ); (yyval.decl) = nullptr;
			} // if
			(yyval.decl) = setAggrLocs( DeclarationNode::newEnum( nullptr, (yyvsp[-3].decl), true, true, (yyvsp[-7].decl) ), (yylsp[-8]), (yyloc), span( (yylsp[-4]), (yylsp[-1]) ) )->addQualifiers( (yyvsp[-6].decl) )->addQualifiers( (yyvsp[0].decl) );
		}
#line 14259 "Parser/parser.cc"
    break;

  case 691: /* $@6: %empty  */
#line 2962 "Parser/parser.yy"
                { typedefTable.makeTypedef( *(yyvsp[-1].tok), "enum_type 1" ); }
#line 14265 "Parser/parser.cc"
    break;

  case 692: /* enum_type: ENUM attribute_list_opt identifier attribute_list_opt $@6 hide_opt '{' enumerator_list comma_opt '}' attribute_list_opt  */
#line 2964 "Parser/parser.yy"
                { (yyval.decl) = setAggrLocs( DeclarationNode::newEnum( (yyvsp[-8].tok), (yyvsp[-3].decl), true, false, nullptr, (yyvsp[-5].enum_hiding) ), (yylsp[-8]), (yyloc), span( (yylsp[-4]), (yylsp[-1]) ) )->addQualifiers( (yyvsp[-9].decl) ->addQualifiers( (yyvsp[-7].decl) ))->addQualifiers( (yyvsp[0].decl) ); }
#line 14271 "Parser/parser.cc"
    break;

  case 693: /* enum_type: ENUM attribute_list_opt typedef_name attribute_list_opt hide_opt '{' enumerator_list comma_opt '}' attribute_list_opt  */
#line 2966 "Parser/parser.yy"
                { (yyval.decl) = setAggrLocs( DeclarationNode::newEnum( (yyvsp[-7].decl)->name, (yyvsp[-3].decl), true, false, nullptr, (yyvsp[-5].enum_hiding) ), (yylsp[-7]), (yyloc), span( (yylsp[-4]), (yylsp[-1]) ) )->addQualifiers( (yyvsp[-8].decl) )->addQualifiers( (yyvsp[-6].decl) )->addQualifiers( (yyvsp[0].decl) ); }
#line 14277 "Parser/parser.cc"
    break;

  case 694: /* $@7: %empty  */
#line 2968 "Parser/parser.yy"
                {
			if ( (yyvsp[-3].decl) && ((yyvsp[-3].decl)->storageClasses.any() || (yyvsp[-3].decl)->type->qualifiers.val != 0) ) {
				SemanticError( (yyloc), "illegal syntax, storage-class and CV qualifiers are not meaningful for enumeration constants, which are const." );
			}
			typedefTable.makeTypedef( *(yyvsp[-1].tok), "enum_type 2" );
		}
#line 14288 "Parser/parser.cc"
    break;

  case 695: /* enum_type: ENUM enumerator_type attribute_list_opt identifier attribute_list_opt $@7 hide_opt '{' enumerator_list comma_opt '}' attribute_list_opt  */
#line 2975 "Parser/parser.yy"
                { (yyval.decl) = setAggrLocs( DeclarationNode::newEnum( (yyvsp[-8].tok), (yyvsp[-3].decl), true, true, (yyvsp[-10].decl), (yyvsp[-5].enum_hiding) ), (yylsp[-8]), (yyloc), span( (yylsp[-4]), (yylsp[-1]) ) )->addQualifiers( (yyvsp[-9].decl) )->addQualifiers( (yyvsp[-7].decl) )->addQualifiers( (yyvsp[0].decl) ); }
#line 14294 "Parser/parser.cc"
    break;

  case 696: /* enum_type: ENUM enumerator_type attribute_list_opt typedef_name attribute_list_opt hide_opt '{' enumerator_list comma_opt '}' attribute_list_opt  */
#line 2977 "Parser/parser.yy"
                { (yyval.decl) = setAggrLocs( DeclarationNode::newEnum( (yyvsp[-7].decl)->name, (yyvsp[-3].decl), true, true, (yyvsp[-9].decl), (yyvsp[-5].enum_hiding) ), (yylsp[-7]), (yyloc), span( (yylsp[-4]), (yylsp[-1]) ) )->addQualifiers( (yyvsp[-8].decl) )->addQualifiers( (yyvsp[-6].decl) )->addQualifiers( (yyvsp[0].decl) ); }
#line 14300 "Parser/parser.cc"
    break;

  case 698: /* enumerator_type: '(' ')'  */
#line 2985 "Parser/parser.yy"
                { (yyval.decl) = nullptr; }
#line 14306 "Parser/parser.cc"
    break;

  case 699: /* enumerator_type: '(' cfa_abstract_parameter_declaration ')'  */
#line 2987 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl); }
#line 14312 "Parser/parser.cc"
    break;

  case 700: /* hide_opt: %empty  */
#line 2992 "Parser/parser.yy"
                { (yyval.enum_hiding) = EnumHiding::Visible; }
#line 14318 "Parser/parser.cc"
    break;

  case 701: /* hide_opt: '!'  */
#line 2994 "Parser/parser.yy"
                { (yyval.enum_hiding) = EnumHiding::Hide; }
#line 14324 "Parser/parser.cc"
    break;

  case 702: /* enum_type_nobody: ENUM attribute_list_opt identifier  */
#line 2999 "Parser/parser.yy"
                {
			typedefTable.makeTypedef( *(yyvsp[0].tok), "enum_type_nobody 1" );
			(yyval.decl) = setAggrLocs( DeclarationNode::newEnum( (yyvsp[0].tok), nullptr, false, false ), (yylsp[0]), (yyloc), CodeLocation() )->addQualifiers( (yyvsp[-1].decl) );
		}
#line 14333 "Parser/parser.cc"
    break;

  case 703: /* enum_type_nobody: ENUM attribute_list_opt type_name  */
#line 3004 "Parser/parser.yy"
                {
			typedefTable.makeTypedef( *(yyvsp[0].type)->symbolic.name, "enum_type_nobody 2" );
			(yyval.decl) = setAggrLocs( DeclarationNode::newEnum( (yyvsp[0].type)->symbolic.name, nullptr, false, false ), (yylsp[0]), (yyloc), CodeLocation() )->addQualifiers( (yyvsp[-1].decl) );
		}
#line 14342 "Parser/parser.cc"
    break;

  case 704: /* enumerator_list: %empty  */
#line 3012 "Parser/parser.yy"
                { SemanticError( (yyloc), "enumeration must have a minimum of one enumerator, empty enumerator list is meaningless." );  (yyval.decl) = nullptr; }
#line 14348 "Parser/parser.cc"
    break;

  case 705: /* enumerator_list: visible_hide_opt identifier_or_type_name enumerator_value_opt  */
#line 3014 "Parser/parser.yy"
                { (yyval.decl) = setExtent( setNameLoc( DeclarationNode::newEnumValueGeneric( (yyvsp[-1].tok), (yyvsp[0].init) ), (yylsp[-1]) ), span( (yylsp[-1]), (yylsp[0]) ) ); }
#line 14354 "Parser/parser.cc"
    break;

  case 706: /* enumerator_list: INLINE type_name  */
#line 3016 "Parser/parser.yy"
                {
			(yyval.decl) = DeclarationNode::newEnumInLine( (yyvsp[0].type)->symbolic.name );
			(yyvsp[0].type)->symbolic.name = nullptr;
			delete (yyvsp[0].type);
		}
#line 14364 "Parser/parser.cc"
    break;

  case 707: /* enumerator_list: enumerator_list ',' visible_hide_opt identifier_or_type_name enumerator_value_opt  */
#line 3022 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-4].decl)->set_last( setExtent( setNameLoc( DeclarationNode::newEnumValueGeneric( (yyvsp[-1].tok), (yyvsp[0].init) ), (yylsp[-1]) ), span( (yylsp[-1]), (yylsp[0]) ) ) ); }
#line 14370 "Parser/parser.cc"
    break;

  case 708: /* enumerator_list: enumerator_list ',' INLINE type_name  */
#line 3024 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-3].decl)->set_last( DeclarationNode::newEnumInLine( (yyvsp[0].type)->symbolic.name )  ); }
#line 14376 "Parser/parser.cc"
    break;

  case 710: /* visible_hide_opt: '^'  */
#line 3030 "Parser/parser.yy"
                { (yyval.enum_hiding) = EnumHiding::Visible; }
#line 14382 "Parser/parser.cc"
    break;

  case 711: /* enumerator_value_opt: %empty  */
#line 3035 "Parser/parser.yy"
                { (yyval.init) = nullptr; }
#line 14388 "Parser/parser.cc"
    break;

  case 712: /* enumerator_value_opt: '=' constant_expression  */
#line 3036 "Parser/parser.yy"
                                                                        { (yyval.init) = new InitializerNode( (yyvsp[0].expr) ); }
#line 14394 "Parser/parser.cc"
    break;

  case 713: /* enumerator_value_opt: '=' '{' initializer_list_opt comma_opt '}'  */
#line 3037 "Parser/parser.yy"
                                                     { (yyval.init) = new InitializerNode( (yyvsp[-2].init), true ); }
#line 14400 "Parser/parser.cc"
    break;

  case 714: /* parameter_list_ellipsis_opt: %empty  */
#line 3046 "Parser/parser.yy"
                { (yyval.decl) = DeclarationNode::newFromTypeData( build_basic_type( TypeData::Void ) ); }
#line 14406 "Parser/parser.cc"
    break;

  case 715: /* parameter_list_ellipsis_opt: ELLIPSIS  */
#line 3048 "Parser/parser.yy"
                { (yyval.decl) = nullptr; }
#line 14412 "Parser/parser.cc"
    break;

  case 717: /* parameter_list_ellipsis_opt: parameter_list ',' ELLIPSIS  */
#line 3051 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-2].decl)->addVarArgs(); }
#line 14418 "Parser/parser.cc"
    break;

  case 719: /* parameter_list: attribute_list parameter_declaration  */
#line 3057 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addQualifiers( (yyvsp[-1].decl) ); }
#line 14424 "Parser/parser.cc"
    break;

  case 721: /* parameter_list: attribute_list abstract_parameter_declaration  */
#line 3060 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addQualifiers( (yyvsp[-1].decl) ); }
#line 14430 "Parser/parser.cc"
    break;

  case 722: /* parameter_list: parameter_list ',' attribute_list_opt parameter_declaration  */
#line 3062 "Parser/parser.yy"
                { (yyvsp[0].decl)->addQualifiers( (yyvsp[-1].decl) ); (yyval.decl) = (yyvsp[-3].decl)->set_last( (yyvsp[0].decl) ); }
#line 14436 "Parser/parser.cc"
    break;

  case 723: /* parameter_list: parameter_list ',' attribute_list_opt abstract_parameter_declaration  */
#line 3064 "Parser/parser.yy"
                { (yyvsp[0].decl)->addQualifiers( (yyvsp[-1].decl) ); (yyval.decl) = (yyvsp[-3].decl)->set_last( (yyvsp[0].decl) ); }
#line 14442 "Parser/parser.cc"
    break;

  case 724: /* cfa_parameter_list_ellipsis_opt: %empty  */
#line 3069 "Parser/parser.yy"
                { (yyval.decl) = DeclarationNode::newFromTypeData( build_basic_type( TypeData::Void ) ); }
#line 14448 "Parser/parser.cc"
    break;

  case 725: /* cfa_parameter_list_ellipsis_opt: ELLIPSIS  */
#line 3071 "Parser/parser.yy"
                { (yyval.decl) = nullptr; }
#line 14454 "Parser/parser.cc"
    break;

  case 728: /* cfa_parameter_list_ellipsis_opt: cfa_parameter_list ',' cfa_abstract_parameter_list  */
#line 3075 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-2].decl)->set_last( (yyvsp[0].decl) ); }
#line 14460 "Parser/parser.cc"
    break;

  case 729: /* cfa_parameter_list_ellipsis_opt: cfa_parameter_list ',' ELLIPSIS  */
#line 3077 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-2].decl)->addVarArgs(); }
#line 14466 "Parser/parser.cc"
    break;

  case 730: /* cfa_parameter_list_ellipsis_opt: cfa_abstract_parameter_list ',' ELLIPSIS  */
#line 3079 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-2].decl)->addVarArgs(); }
#line 14472 "Parser/parser.cc"
    break;

  case 732: /* cfa_parameter_list: cfa_abstract_parameter_list ',' cfa_parameter_declaration  */
#line 3087 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-2].decl)->set_last( (yyvsp[0].decl) ); }
#line 14478 "Parser/parser.cc"
    break;

  case 733: /* cfa_parameter_list: cfa_parameter_list ',' cfa_parameter_declaration  */
#line 3089 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-2].decl)->set_last( (yyvsp[0].decl) ); }
#line 14484 "Parser/parser.cc"
    break;

  case 734: /* cfa_parameter_list: cfa_parameter_list ',' cfa_abstract_parameter_list ',' cfa_parameter_declaration  */
#line 3091 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-4].decl)->set_last( (yyvsp[-2].decl) )->set_last( (yyvsp[0].decl) ); }
#line 14490 "Parser/parser.cc"
    break;

  case 736: /* cfa_abstract_parameter_list: cfa_abstract_parameter_list ',' cfa_abstract_parameter_declaration  */
#line 3097 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-2].decl)->set_last( (yyvsp[0].decl) ); }
#line 14496 "Parser/parser.cc"
    break;

  case 737: /* parameter_declaration: declaration_specifier_nobody identifier_parameter_declarator default_initializer_opt  */
#line 3106 "Parser/parser.yy"
                { (yyval.decl) = setExtent( (yyvsp[-1].decl)->addType( (yyvsp[-2].decl) ), (yyloc) )->addInitializer( (yyvsp[0].expr) ? new InitializerNode( (yyvsp[0].expr) ) : nullptr ); }
#line 14502 "Parser/parser.cc"
    break;

  case 738: /* parameter_declaration: declaration_specifier_nobody type_parameter_redeclarator default_initializer_opt  */
#line 3108 "Parser/parser.yy"
                { (yyval.decl) = setExtent( (yyvsp[-1].decl)->addType( (yyvsp[-2].decl) ), (yyloc) )->addInitializer( (yyvsp[0].expr) ? new InitializerNode( (yyvsp[0].expr) ) : nullptr ); }
#line 14508 "Parser/parser.cc"
    break;

  case 739: /* abstract_parameter_declaration: declaration_specifier_nobody default_initializer_opt  */
#line 3113 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl)->addInitializer( (yyvsp[0].expr) ? new InitializerNode( (yyvsp[0].expr) ) : nullptr ); }
#line 14514 "Parser/parser.cc"
    break;

  case 740: /* abstract_parameter_declaration: declaration_specifier_nobody abstract_parameter_declarator default_initializer_opt  */
#line 3115 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl)->addType( (yyvsp[-2].decl) )->addInitializer( (yyvsp[0].expr) ? new InitializerNode( (yyvsp[0].expr) ) : nullptr ); }
#line 14520 "Parser/parser.cc"
    break;

  case 742: /* cfa_parameter_declaration: cfa_identifier_parameter_declarator_no_tuple identifier_or_type_name default_initializer_opt  */
#line 3121 "Parser/parser.yy"
                { (yyval.decl) = setNameLoc( (yyvsp[-2].decl)->addName( (yyvsp[-1].tok) ), (yylsp[-1]) ); }
#line 14526 "Parser/parser.cc"
    break;

  case 743: /* cfa_parameter_declaration: cfa_abstract_tuple identifier_or_type_name default_initializer_opt  */
#line 3124 "Parser/parser.yy"
                { (yyval.decl) = setNameLoc( (yyvsp[-2].decl)->addName( (yyvsp[-1].tok) ), (yylsp[-1]) ); }
#line 14532 "Parser/parser.cc"
    break;

  case 744: /* cfa_parameter_declaration: type_qualifier_list cfa_abstract_tuple identifier_or_type_name default_initializer_opt  */
#line 3126 "Parser/parser.yy"
                { (yyval.decl) = setNameLoc( (yyvsp[-2].decl)->addName( (yyvsp[-1].tok) ), (yylsp[-1]) )->addQualifiers( (yyvsp[-3].decl) ); }
#line 14538 "Parser/parser.cc"
    break;

  case 749: /* cfa_abstract_parameter_declaration: type_qualifier_list cfa_abstract_tuple  */
#line 3136 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addQualifiers( (yyvsp[-1].decl) ); }
#line 14544 "Parser/parser.cc"
    break;

  case 751: /* identifier_list: identifier  */
#line 3146 "Parser/parser.yy"
                { (yyval.decl) = setNameLoc( DeclarationNode::newName( (yyvsp[0].tok) ), (yylsp[0]) ); }
#line 14550 "Parser/parser.cc"
    break;

  case 752: /* identifier_list: identifier_list ',' identifier  */
#line 3148 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-2].decl)->set_last( setNameLoc( DeclarationNode::newName( (yyvsp[0].tok) ), (yylsp[0]) ) ); }
#line 14556 "Parser/parser.cc"
    break;

  case 754: /* type_no_function: type_specifier abstract_declarator  */
#line 3154 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addType( (yyvsp[-1].decl) ); }
#line 14562 "Parser/parser.cc"
    break;

  case 757: /* type: attribute_list type_no_function  */
#line 3161 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addQualifiers( (yyvsp[-1].decl) ); }
#line 14568 "Parser/parser.cc"
    break;

  case 759: /* type: attribute_list cfa_abstract_function  */
#line 3164 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addQualifiers( (yyvsp[-1].decl) ); }
#line 14574 "Parser/parser.cc"
    break;

  case 760: /* initializer_opt: %empty  */
#line 3169 "Parser/parser.yy"
                { (yyval.init) = nullptr; }
#line 14580 "Parser/parser.cc"
    break;

  case 761: /* initializer_opt: simple_assignment_operator initializer  */
#line 3170 "Parser/parser.yy"
                                                        { (yyval.init) = (yyvsp[-1].oper) == OperKinds::Assign ? (yyvsp[0].init) : (yyvsp[0].init)->set_maybeConstructed( false ); }
#line 14586 "Parser/parser.cc"
    break;

  case 762: /* initializer_opt: '=' VOID  */
#line 3171 "Parser/parser.yy"
                                                                                        { (yyval.init) = new InitializerNode( true ); }
#line 14592 "Parser/parser.cc"
    break;

  case 763: /* initializer_opt: '{' initializer_list_opt comma_opt '}'  */
#line 3172 "Parser/parser.yy"
                                                        { (yyval.init) = new InitializerNode( (yyvsp[-2].init), true ); }
#line 14598 "Parser/parser.cc"
    break;

  case 764: /* initializer: assignment_expression  */
#line 3176 "Parser/parser.yy"
                                                                        { (yyval.init) = new InitializerNode( (yyvsp[0].expr) ); }
#line 14604 "Parser/parser.cc"
    break;

  case 765: /* initializer: '{' initializer_list_opt comma_opt '}'  */
#line 3177 "Parser/parser.yy"
                                                        { (yyval.init) = new InitializerNode( (yyvsp[-2].init), true ); }
#line 14610 "Parser/parser.cc"
    break;

  case 766: /* initializer_list_opt: %empty  */
#line 3182 "Parser/parser.yy"
                { (yyval.init) = nullptr; }
#line 14616 "Parser/parser.cc"
    break;

  case 768: /* initializer_list_opt: designation initializer  */
#line 3184 "Parser/parser.yy"
                                                                        { (yyval.init) = (yyvsp[0].init)->set_designators( (yyvsp[-1].expr) ); }
#line 14622 "Parser/parser.cc"
    break;

  case 769: /* initializer_list_opt: initializer_list_opt ',' initializer  */
#line 3185 "Parser/parser.yy"
                                                        { (yyval.init) = (yyvsp[-2].init)->set_last( (yyvsp[0].init) ); }
#line 14628 "Parser/parser.cc"
    break;

  case 770: /* initializer_list_opt: initializer_list_opt ',' designation initializer  */
#line 3186 "Parser/parser.yy"
                                                           { (yyval.init) = (yyvsp[-3].init)->set_last( (yyvsp[0].init)->set_designators( (yyvsp[-1].expr) ) ); }
#line 14634 "Parser/parser.cc"
    break;

  case 772: /* designation: identifier_at ':'  */
#line 3202 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( build_varref( (yylsp[-1]), (yyvsp[-1].tok) ) ); }
#line 14640 "Parser/parser.cc"
    break;

  case 774: /* designator_list: designator_list designator  */
#line 3208 "Parser/parser.yy"
                { (yyval.expr) = (yyvsp[-1].expr)->set_last( (yyvsp[0].expr) ); }
#line 14646 "Parser/parser.cc"
    break;

  case 775: /* designator: '.' identifier_at  */
#line 3213 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( build_varref( (yylsp[0]), (yyvsp[0].tok) ) ); }
#line 14652 "Parser/parser.cc"
    break;

  case 776: /* designator: '[' constant_expression ']'  */
#line 3215 "Parser/parser.yy"
                { (yyval.expr) = (yyvsp[-1].expr); }
#line 14658 "Parser/parser.cc"
    break;

  case 777: /* designator: '[' subrange ']'  */
#line 3217 "Parser/parser.yy"
                { (yyval.expr) = (yyvsp[-1].expr); }
#line 14664 "Parser/parser.cc"
    break;

  case 778: /* designator: '[' constant_expression ELLIPSIS constant_expression ']'  */
#line 3219 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( new ast::RangeExpr( (yyloc), maybeMoveBuild( (yyvsp[-3].expr) ), maybeMoveBuild( (yyvsp[-1].expr) ) ) ); }
#line 14670 "Parser/parser.cc"
    break;

  case 779: /* designator: '.' '[' field_name_list ']'  */
#line 3221 "Parser/parser.yy"
                { (yyval.expr) = (yyvsp[-1].expr); }
#line 14676 "Parser/parser.cc"
    break;

  case 781: /* type_parameter_list: type_parameter_list ',' type_parameter  */
#line 3245 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-2].decl)->set_last( (yyvsp[0].decl) ); }
#line 14682 "Parser/parser.cc"
    break;

  case 782: /* type_initializer_opt: %empty  */
#line 3250 "Parser/parser.yy"
                { (yyval.decl) = nullptr; }
#line 14688 "Parser/parser.cc"
    break;

  case 783: /* type_initializer_opt: '=' type  */
#line 3252 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl); }
#line 14694 "Parser/parser.cc"
    break;

  case 784: /* $@8: %empty  */
#line 3257 "Parser/parser.yy"
                { typedefTable.addToScope( *(yyvsp[0].tok), TYPEDEFname, "type_parameter 1" ); }
#line 14700 "Parser/parser.cc"
    break;

  case 785: /* type_parameter: type_class identifier_or_type_name $@8 type_initializer_opt assertion_list_opt  */
#line 3259 "Parser/parser.yy"
                { (yyval.decl) = setExtent( setNameLoc( DeclarationNode::newTypeParam( (yyvsp[-4].tclass), (yyvsp[-3].tok) ), (yylsp[-3]) ), (yyloc) )->addTypeInitializer( (yyvsp[-1].decl) )->addAssertions( (yyvsp[0].decl) ); }
#line 14706 "Parser/parser.cc"
    break;

  case 786: /* $@9: %empty  */
#line 3261 "Parser/parser.yy"
                { typedefTable.addToScope( *(yyvsp[-1].tok), TYPEDEFname, "type_parameter 2" ); }
#line 14712 "Parser/parser.cc"
    break;

  case 787: /* type_parameter: identifier_or_type_name new_type_class $@9 type_initializer_opt assertion_list_opt  */
#line 3263 "Parser/parser.yy"
                { (yyval.decl) = setExtent( setNameLoc( DeclarationNode::newTypeParam( (yyvsp[-3].tclass), (yyvsp[-4].tok) ), (yylsp[-4]) ), (yyloc) )->addTypeInitializer( (yyvsp[-1].decl) )->addAssertions( (yyvsp[0].decl) ); }
#line 14718 "Parser/parser.cc"
    break;

  case 788: /* type_parameter: '[' identifier_or_type_name ']' assertion_list_opt  */
#line 3265 "Parser/parser.yy"
                {
			typedefTable.addToScope( *(yyvsp[-2].tok), TYPEDIMname, "type_parameter 3" );
			(yyval.decl) = setExtent( setNameLoc( DeclarationNode::newTypeParam( ast::TypeDecl::Dimension, (yyvsp[-2].tok) ), (yylsp[-2]) ), (yyloc) )->addAssertions( (yyvsp[0].decl) );
		}
#line 14727 "Parser/parser.cc"
    break;

  case 789: /* type_parameter: assertion_list  */
#line 3272 "Parser/parser.yy"
                { (yyval.decl) = DeclarationNode::newTypeParam( ast::TypeDecl::Dtype, new string( "" ) )->addAssertions( (yyvsp[0].decl) ); }
#line 14733 "Parser/parser.cc"
    break;

  case 790: /* type_parameter: ENUM '(' identifier_or_type_name ')' identifier_or_type_name new_type_class type_initializer_opt assertion_list_opt  */
#line 3274 "Parser/parser.yy"
                {	
			typedefTable.addToScope( *(yyvsp[-5].tok), TYPEDIMname, "type_parameter 4" );
			typedefTable.addToScope( *(yyvsp[-3].tok), TYPEDIMname, "type_parameter 5" );
			(yyval.decl) = setExtent( setNameLoc( DeclarationNode::newTypeParam( (yyvsp[-2].tclass), (yyvsp[-3].tok) ), (yylsp[-3]) ), (yyloc) )->addTypeInitializer( (yyvsp[-1].decl) )->addAssertions( (yyvsp[0].decl) );
		}
#line 14743 "Parser/parser.cc"
    break;

  case 791: /* new_type_class: %empty  */
#line 3283 "Parser/parser.yy"
                { (yyval.tclass) = ast::TypeDecl::Otype; }
#line 14749 "Parser/parser.cc"
    break;

  case 792: /* new_type_class: '&'  */
#line 3285 "Parser/parser.yy"
                { (yyval.tclass) = ast::TypeDecl::Dtype; }
#line 14755 "Parser/parser.cc"
    break;

  case 793: /* new_type_class: '*'  */
#line 3287 "Parser/parser.yy"
                { (yyval.tclass) = ast::TypeDecl::DStype; }
#line 14761 "Parser/parser.cc"
    break;

  case 794: /* new_type_class: ELLIPSIS  */
#line 3291 "Parser/parser.yy"
                { (yyval.tclass) = ast::TypeDecl::Ttype; }
#line 14767 "Parser/parser.cc"
    break;

  case 795: /* type_class: OTYPE  */
#line 3296 "Parser/parser.yy"
                { SemanticError( (yyloc), "otype keyword is deprecated, use T " ); }
#line 14773 "Parser/parser.cc"
    break;

  case 796: /* type_class: DTYPE  */
#line 3298 "Parser/parser.yy"
                { SemanticError( (yyloc), "dtype keyword is deprecated, use T &" ); }
#line 14779 "Parser/parser.cc"
    break;

  case 797: /* type_class: FTYPE  */
#line 3300 "Parser/parser.yy"
                { (yyval.tclass) = ast::TypeDecl::Ftype; }
#line 14785 "Parser/parser.cc"
    break;

  case 798: /* type_class: TTYPE  */
#line 3302 "Parser/parser.yy"
                { SemanticError( (yyloc), "ttype keyword is deprecated, use T ..." ); }
#line 14791 "Parser/parser.cc"
    break;

  case 799: /* assertion_list_opt: %empty  */
#line 3307 "Parser/parser.yy"
                { (yyval.decl) = nullptr; }
#line 14797 "Parser/parser.cc"
    break;

  case 802: /* assertion_list: assertion_list assertion  */
#line 3314 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl)->set_last( (yyvsp[0].decl) ); }
#line 14803 "Parser/parser.cc"
    break;

  case 803: /* assertion: '|' identifier_or_type_name '(' type_list ')'  */
#line 3319 "Parser/parser.yy"
                { (yyval.decl) = DeclarationNode::newTraitUse( (yyvsp[-3].tok), (yyvsp[-1].expr) ); setTypeNameLoc( (yyval.decl)->type->aggInst.aggregate, (yylsp[-3]) ); }
#line 14809 "Parser/parser.cc"
    break;

  case 804: /* assertion: '|' '{' trait_declaration_list '}'  */
#line 3321 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl); }
#line 14815 "Parser/parser.cc"
    break;

  case 805: /* type_list: type  */
#line 3328 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( new ast::TypeExpr( (yyloc), maybeMoveBuildType( (yyvsp[0].decl) ) ) ); }
#line 14821 "Parser/parser.cc"
    break;

  case 807: /* type_list: type_list ',' type  */
#line 3331 "Parser/parser.yy"
                { (yyval.expr) = (yyvsp[-2].expr)->set_last( new ExpressionNode( new ast::TypeExpr( (yyloc), maybeMoveBuildType( (yyvsp[0].decl) ) ) ) ); }
#line 14827 "Parser/parser.cc"
    break;

  case 808: /* type_list: type_list ',' assignment_expression  */
#line 3333 "Parser/parser.yy"
                { (yyval.expr) = (yyvsp[-2].expr)->set_last( (yyvsp[0].expr) ); }
#line 14833 "Parser/parser.cc"
    break;

  case 809: /* type_declaring_list: OTYPE type_declarator  */
#line 3338 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl); }
#line 14839 "Parser/parser.cc"
    break;

  case 810: /* type_declaring_list: storage_class_list OTYPE type_declarator  */
#line 3340 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addQualifiers( (yyvsp[-2].decl) ); }
#line 14845 "Parser/parser.cc"
    break;

  case 811: /* type_declaring_list: type_declaring_list ',' type_declarator  */
#line 3342 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-2].decl)->set_last( (yyvsp[0].decl)->copySpecifiers( (yyvsp[-2].decl) ) ); }
#line 14851 "Parser/parser.cc"
    break;

  case 812: /* type_declarator: type_declarator_name assertion_list_opt  */
#line 3347 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl)->addAssertions( (yyvsp[0].decl) ); }
#line 14857 "Parser/parser.cc"
    break;

  case 813: /* type_declarator: type_declarator_name assertion_list_opt '=' type  */
#line 3349 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-3].decl)->addAssertions( (yyvsp[-2].decl) )->addType( (yyvsp[0].decl) ); }
#line 14863 "Parser/parser.cc"
    break;

  case 814: /* type_declarator_name: identifier_or_type_name  */
#line 3354 "Parser/parser.yy"
                {
			typedefTable.addToEnclosingScope( *(yyvsp[0].tok), TYPEDEFname, "type_declarator_name 1" );
			(yyval.decl) = setNameLoc( DeclarationNode::newTypeDecl( (yyvsp[0].tok), nullptr ), (yylsp[0]) );
		}
#line 14872 "Parser/parser.cc"
    break;

  case 815: /* type_declarator_name: identifier_or_type_name '(' type_parameter_list ')'  */
#line 3359 "Parser/parser.yy"
                {
			typedefTable.addToEnclosingScope( *(yyvsp[-3].tok), TYPEGENname, "type_declarator_name 2" );
			(yyval.decl) = setNameLoc( DeclarationNode::newTypeDecl( (yyvsp[-3].tok), (yyvsp[-1].decl) ), (yylsp[-3]) );
		}
#line 14881 "Parser/parser.cc"
    break;

  case 816: /* trait_specifier: TRAIT identifier_or_type_name '(' type_parameter_list ')' '{' '}'  */
#line 3367 "Parser/parser.yy"
                {
			SemanticWarning( (yyloc), Warning::DeprecTraitSyntax );
			(yyval.decl) = setAggrLocs( DeclarationNode::newTrait( (yyvsp[-5].tok), (yyvsp[-3].decl), nullptr ), (yylsp[-5]), (yyloc), span( (yylsp[-1]), (yylsp[0]) ) );
		}
#line 14890 "Parser/parser.cc"
    break;

  case 817: /* trait_specifier: forall TRAIT identifier_or_type_name '{' '}'  */
#line 3372 "Parser/parser.yy"
                { (yyval.decl) = setAggrLocs( DeclarationNode::newTrait( (yyvsp[-2].tok), (yyvsp[-4].decl), nullptr ), (yylsp[-2]), (yyloc), span( (yylsp[-1]), (yylsp[0]) ) ); }
#line 14896 "Parser/parser.cc"
    break;

  case 818: /* trait_specifier: TRAIT identifier_or_type_name '(' type_parameter_list ')' '{' trait_declaration_list '}'  */
#line 3374 "Parser/parser.yy"
                {
			SemanticWarning( (yyloc), Warning::DeprecTraitSyntax );
			(yyval.decl) = setAggrLocs( DeclarationNode::newTrait( (yyvsp[-6].tok), (yyvsp[-4].decl), (yyvsp[-1].decl) ), (yylsp[-6]), (yyloc), span( (yylsp[-2]), (yylsp[0]) ) );
		}
#line 14905 "Parser/parser.cc"
    break;

  case 819: /* trait_specifier: forall TRAIT identifier_or_type_name '{' trait_declaration_list '}'  */
#line 3379 "Parser/parser.yy"
                { (yyval.decl) = setAggrLocs( DeclarationNode::newTrait( (yyvsp[-3].tok), (yyvsp[-5].decl), (yyvsp[-1].decl) ), (yylsp[-3]), (yyloc), span( (yylsp[-2]), (yylsp[0]) ) ); }
#line 14911 "Parser/parser.cc"
    break;

  case 821: /* trait_declaration_list: trait_declaration_list trait_declaration  */
#line 3385 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl)->set_last( (yyvsp[0].decl) ); }
#line 14917 "Parser/parser.cc"
    break;

  case 826: /* cfa_trait_declaring_list: cfa_trait_declaring_list ',' identifier_or_type_name  */
#line 3397 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-2].decl)->set_last( setNameLoc( (yyvsp[-2].decl)->cloneType( (yyvsp[0].tok) ), (yylsp[0]) ) ); }
#line 14923 "Parser/parser.cc"
    break;

  case 827: /* trait_declaring_list: type_specifier_nobody declarator  */
#line 3403 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addType( (yyvsp[-1].decl) ); }
#line 14929 "Parser/parser.cc"
    break;

  case 828: /* trait_declaring_list: trait_declaring_list ',' declarator  */
#line 3405 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-2].decl)->set_last( (yyvsp[-2].decl)->cloneBaseType( (yyvsp[0].decl) ) ); }
#line 14935 "Parser/parser.cc"
    break;

  case 829: /* trait_declaring_list: error  */
#line 3407 "Parser/parser.yy"
                { SemanticError( (yyloc), "Possible cause is declaring an aggregate or enumeration type in a trait." ); (yyval.decl) = nullptr; }
#line 14941 "Parser/parser.cc"
    break;

  case 832: /* top_definition_list: attribute_list_opt recovery_push external_definition recovery_pop  */
#line 3419 "Parser/parser.yy"
                { distAttr( (yyvsp[-3].decl), (yyvsp[-1].decl) ); addToParseTree( (yyvsp[-1].decl) ); (yyval.decl) = (yyvsp[-1].decl); }
#line 14947 "Parser/parser.cc"
    break;

  case 833: /* top_definition_list: top_definition_list attribute_list_opt recovery_push external_definition recovery_pop  */
#line 3421 "Parser/parser.yy"
                {
			distAttr( (yyvsp[-3].decl), (yyvsp[-1].decl) );
			if ( ! (yyvsp[-4].decl) && (yyvsp[-1].decl) ) (yyvsp[-1].decl)->addQualifiers( (yyvsp[-3].decl) );
			addToParseTree( (yyvsp[-1].decl) );
			(yyval.decl) = (yyvsp[-4].decl) ? (yyvsp[-4].decl) : (yyvsp[-1].decl);
		}
#line 14958 "Parser/parser.cc"
    break;

  case 834: /* external_definition_list_opt: %empty  */
#line 3431 "Parser/parser.yy"
                { (yyval.decl) = nullptr; }
#line 14964 "Parser/parser.cc"
    break;

  case 836: /* external_definition_list: attribute_list_opt recovery_push external_definition recovery_pop  */
#line 3437 "Parser/parser.yy"
                { distAttr( (yyvsp[-3].decl), (yyvsp[-1].decl) ); (yyval.decl) = (yyvsp[-1].decl); }
#line 14970 "Parser/parser.cc"
    break;

  case 837: /* external_definition_list: external_definition_list attribute_list_opt recovery_push external_definition recovery_pop  */
#line 3439 "Parser/parser.yy"
                { distAttr( (yyvsp[-3].decl), (yyvsp[-1].decl) ); (yyval.decl) = (yyvsp[-4].decl) ? (yyvsp[-4].decl)->set_last( (yyvsp[-1].decl) ) : (yyvsp[-1].decl)->addQualifiers( (yyvsp[-3].decl) ); }
#line 14976 "Parser/parser.cc"
    break;

  case 838: /* up: %empty  */
#line 3443 "Parser/parser.yy"
                { typedefTable.up( forall ); forall = false; }
#line 14982 "Parser/parser.cc"
    break;

  case 839: /* down: %empty  */
#line 3447 "Parser/parser.yy"
                { typedefTable.down(); }
#line 14988 "Parser/parser.cc"
    break;

  case 840: /* external_definition: DIRECTIVE  */
#line 3452 "Parser/parser.yy"
                { (yyval.decl) = DeclarationNode::newDirectiveStmt( new StatementNode( build_directive( (yyloc), (yyvsp[0].tok) ) ) ); }
#line 14994 "Parser/parser.cc"
    break;

  case 841: /* external_definition: declaration  */
#line 3454 "Parser/parser.yy"
                {
			// Variable declarations of anonymous types requires creating a unique type-name across multiple translation
			// unit, which is a dubious task, especially because C uses name rather than structural typing; hence it is
			// disallowed at the moment.
			if ( (yyvsp[0].decl)->linkage == ast::Linkage::Cforall && ! (yyvsp[0].decl)->storageClasses.is_static &&
				 (yyvsp[0].decl)->type && (yyvsp[0].decl)->type->kind == TypeData::AggregateInst ) {
				if ( (yyvsp[0].decl)->type->aggInst.aggregate->aggregate.anon ) {
					SemanticError( (yyloc), "extern anonymous aggregate is currently unimplemented." ); (yyval.decl) = nullptr;
				}
			}
		}
#line 15010 "Parser/parser.cc"
    break;

  case 842: /* external_definition: IDENTIFIER IDENTIFIER  */
#line 3466 "Parser/parser.yy"
                { IdentifierBeforeIdentifier( *(yyvsp[-1].tok).str, *(yyvsp[0].tok).str, " declaration" ); YYERROR; }
#line 15016 "Parser/parser.cc"
    break;

  case 843: /* external_definition: IDENTIFIER type_qualifier  */
#line 3468 "Parser/parser.yy"
                { IdentifierBeforeType( *(yyvsp[-1].tok).str, "type qualifier" ); YYERROR; }
#line 15022 "Parser/parser.cc"
    break;

  case 844: /* external_definition: IDENTIFIER storage_class  */
#line 3470 "Parser/parser.yy"
                { IdentifierBeforeType( *(yyvsp[-1].tok).str, "storage class" ); YYERROR; }
#line 15028 "Parser/parser.cc"
    break;

  case 845: /* external_definition: IDENTIFIER basic_type_name  */
#line 3472 "Parser/parser.yy"
                { IdentifierBeforeType( *(yyvsp[-1].tok).str, "type" ); YYERROR; }
#line 15034 "Parser/parser.cc"
    break;

  case 846: /* external_definition: IDENTIFIER TYPEDEFname  */
#line 3474 "Parser/parser.yy"
                { IdentifierBeforeType( *(yyvsp[-1].tok).str, "type" ); YYERROR; }
#line 15040 "Parser/parser.cc"
    break;

  case 847: /* external_definition: IDENTIFIER TYPEGENname  */
#line 3476 "Parser/parser.yy"
                { IdentifierBeforeType( *(yyvsp[-1].tok).str, "type" ); YYERROR; }
#line 15046 "Parser/parser.cc"
    break;

  case 849: /* external_definition: EXTENSION external_definition  */
#line 3479 "Parser/parser.yy"
                {
			distExt( (yyvsp[0].decl) );								// mark all fields in list
			(yyval.decl) = (yyvsp[0].decl);
		}
#line 15055 "Parser/parser.cc"
    break;

  case 850: /* external_definition: ASM '(' string_literal ')' ';'  */
#line 3484 "Parser/parser.yy"
                { (yyval.decl) = DeclarationNode::newAsmStmt( new StatementNode( build_asm( (yyloc), false, (yyvsp[-2].expr), nullptr ) ) ); }
#line 15061 "Parser/parser.cc"
    break;

  case 851: /* $@10: %empty  */
#line 3486 "Parser/parser.yy"
                {
			linkageStack.push( linkage );				// handle nested extern "C"/"Cforall"
			linkage = ast::Linkage::update( (yyloc), linkage, (yyvsp[0].tok) );
		}
#line 15070 "Parser/parser.cc"
    break;

  case 852: /* external_definition: EXTERN STRINGliteral $@10 up external_definition down  */
#line 3491 "Parser/parser.yy"
                {
			linkage = linkageStack.top();
			linkageStack.pop();
			(yyval.decl) = (yyvsp[-1].decl);
		}
#line 15080 "Parser/parser.cc"
    break;

  case 853: /* $@11: %empty  */
#line 3497 "Parser/parser.yy"
                {
			linkageStack.push( linkage );				// handle nested extern "C"/"Cforall"
			linkage = ast::Linkage::update( (yyloc), linkage, (yyvsp[0].tok) );
		}
#line 15089 "Parser/parser.cc"
    break;

  case 854: /* external_definition: EXTERN STRINGliteral $@11 '{' up external_definition_list_opt down '}'  */
#line 3502 "Parser/parser.yy"
                {
			linkage = linkageStack.top();
			linkageStack.pop();
			(yyval.decl) = (yyvsp[-2].decl);
		}
#line 15099 "Parser/parser.cc"
    break;

  case 855: /* $@12: %empty  */
#line 3509 "Parser/parser.yy"
                {
			if ( (yyvsp[0].decl)->type->qualifiers.any() ) {
				SemanticError( (yyloc), "illegal syntax, CV qualifiers cannot be distributed; only storage-class and forall qualifiers." );
			}
			if ( (yyvsp[0].decl)->type->forall ) forall = true;		// remember generic type
		}
#line 15110 "Parser/parser.cc"
    break;

  case 856: /* external_definition: type_qualifier_list $@12 '{' up external_definition_list_opt down '}'  */
#line 3516 "Parser/parser.yy"
                {
			distQual( (yyvsp[-2].decl), (yyvsp[-6].decl) );
			forall = false;
			(yyval.decl) = (yyvsp[-2].decl);
		}
#line 15120 "Parser/parser.cc"
    break;

  case 857: /* $@13: %empty  */
#line 3522 "Parser/parser.yy"
                {
			if ( (yyvsp[0].decl)->type && (yyvsp[0].decl)->type->qualifiers.any() ) {
				SemanticError( (yyloc), "illegal syntax, CV qualifiers cannot be distributed; only storage-class and forall qualifiers." );
			}
			if ( (yyvsp[0].decl)->type && (yyvsp[0].decl)->type->forall ) forall = true; // remember generic type
		}
#line 15131 "Parser/parser.cc"
    break;

  case 858: /* external_definition: declaration_qualifier_list $@13 '{' up external_definition_list_opt down '}'  */
#line 3529 "Parser/parser.yy"
                {
			distQual( (yyvsp[-2].decl), (yyvsp[-6].decl) );
			forall = false;
			(yyval.decl) = (yyvsp[-2].decl);
		}
#line 15141 "Parser/parser.cc"
    break;

  case 859: /* $@14: %empty  */
#line 3535 "Parser/parser.yy"
                {
			if ( ((yyvsp[-1].decl)->type && (yyvsp[-1].decl)->type->qualifiers.any()) || ((yyvsp[0].decl)->type && (yyvsp[0].decl)->type->qualifiers.any()) ) {
				SemanticError( (yyloc), "illegal syntax, CV qualifiers cannot be distributed; only storage-class and forall qualifiers." );
			}
			if ( ((yyvsp[-1].decl)->type && (yyvsp[-1].decl)->type->forall) || ((yyvsp[0].decl)->type && (yyvsp[0].decl)->type->forall) ) forall = true; // remember generic type
		}
#line 15152 "Parser/parser.cc"
    break;

  case 860: /* external_definition: declaration_qualifier_list type_qualifier_list $@14 '{' up external_definition_list_opt down '}'  */
#line 3542 "Parser/parser.yy"
                {
			distQual( (yyvsp[-2].decl), (yyvsp[-7].decl)->addQualifiers( (yyvsp[-6].decl) ) );
			forall = false;
			(yyval.decl) = (yyvsp[-2].decl);
		}
#line 15162 "Parser/parser.cc"
    break;

  case 861: /* external_definition: ';'  */
#line 3548 "Parser/parser.yy"
                { (yyval.decl) = nullptr; }
#line 15168 "Parser/parser.cc"
    break;

  case 862: /* external_definition: error  */
#line 3550 "Parser/parser.yy"
                { if ( ! LSP::enabled ) YYABORT; recoverFromSyntaxError(); (yyval.decl) = nullptr; }
#line 15174 "Parser/parser.cc"
    break;

  case 863: /* external_definition: error compound_statement  */
#line 3552 "Parser/parser.yy"
                { if ( ! LSP::enabled ) YYABORT; recoverFromSyntaxError(); (yyval.decl) = nullptr; }
#line 15180 "Parser/parser.cc"
    break;

  case 864: /* external_function_definition: function_definition  */
#line 3557 "Parser/parser.yy"
                { (yyval.decl) = setExtent( (yyvsp[0].decl), (yyloc) ); }
#line 15186 "Parser/parser.cc"
    break;

  case 865: /* external_function_definition: function_declarator compound_statement  */
#line 3564 "Parser/parser.yy"
                { (yyval.decl) = setExtent( (yyvsp[-1].decl)->addFunctionBody( (yyvsp[0].stmt) ), (yyloc) ); }
#line 15192 "Parser/parser.cc"
    break;

  case 866: /* external_function_definition: KR_function_declarator KR_parameter_list_opt compound_statement  */
#line 3566 "Parser/parser.yy"
                { (yyval.decl) = setExtent( (yyvsp[-2].decl)->addOldDeclList( (yyvsp[-1].decl) )->addFunctionBody( (yyvsp[0].stmt) ), (yyloc) ); }
#line 15198 "Parser/parser.cc"
    break;

  case 867: /* with_clause_opt: %empty  */
#line 3571 "Parser/parser.yy"
                { (yyval.expr) = nullptr; forall = false; }
#line 15204 "Parser/parser.cc"
    break;

  case 868: /* with_clause_opt: WITH '(' type_list ')' attribute_list_opt  */
#line 3573 "Parser/parser.yy"
                {
			(yyval.expr) = (yyvsp[-2].expr); forall = false;
			if ( (yyvsp[0].decl) ) {
				SemanticError( (yyloc), "illegal syntax, attributes cannot be associated with function body. Move attribute(s) before \"with\" clause." );
				(yyval.expr) = nullptr;
			} // if
		}
#line 15216 "Parser/parser.cc"
    break;

  case 869: /* function_definition: cfa_function_declaration with_clause_opt compound_statement  */
#line 3584 "Parser/parser.yy"
                {
			// Add the function body to the last identifier in the function definition list, i.e., foo3:
			//   [const double] foo1(), foo2( int ), foo3( double ) { return 3.0; }
			(yyvsp[-2].decl)->get_last()->addFunctionBody( (yyvsp[0].stmt), (yyvsp[-1].expr) );
			(yyval.decl) = (yyvsp[-2].decl);
		}
#line 15227 "Parser/parser.cc"
    break;

  case 870: /* function_definition: declaration_specifier function_declarator with_clause_opt compound_statement  */
#line 3591 "Parser/parser.yy"
                {
			rebindForall( (yyvsp[-3].decl), (yyvsp[-2].decl) );
			(yyval.decl) = (yyvsp[-2].decl)->addFunctionBody( (yyvsp[0].stmt), (yyvsp[-1].expr) )->addType( (yyvsp[-3].decl) );
		}
#line 15236 "Parser/parser.cc"
    break;

  case 871: /* function_definition: declaration_specifier function_type_redeclarator with_clause_opt compound_statement  */
#line 3596 "Parser/parser.yy"
                {
			rebindForall( (yyvsp[-3].decl), (yyvsp[-2].decl) );
			(yyval.decl) = (yyvsp[-2].decl)->addFunctionBody( (yyvsp[0].stmt), (yyvsp[-1].expr) )->addType( (yyvsp[-3].decl) );
		}
#line 15245 "Parser/parser.cc"
    break;

  case 872: /* function_definition: type_qualifier_list function_declarator with_clause_opt compound_statement  */
#line 3602 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-2].decl)->addFunctionBody( (yyvsp[0].stmt), (yyvsp[-1].expr) )->addQualifiers( (yyvsp[-3].decl) ); }
#line 15251 "Parser/parser.cc"
    break;

  case 873: /* function_definition: declaration_qualifier_list function_declarator with_clause_opt compound_statement  */
#line 3605 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-2].decl)->addFunctionBody( (yyvsp[0].stmt), (yyvsp[-1].expr) )->addQualifiers( (yyvsp[-3].decl) ); }
#line 15257 "Parser/parser.cc"
    break;

  case 874: /* function_definition: declaration_qualifier_list type_qualifier_list function_declarator with_clause_opt compound_statement  */
#line 3608 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-2].decl)->addFunctionBody( (yyvsp[0].stmt), (yyvsp[-1].expr) )->addQualifiers( (yyvsp[-3].decl) )->addQualifiers( (yyvsp[-4].decl) ); }
#line 15263 "Parser/parser.cc"
    break;

  case 875: /* function_definition: declaration_specifier KR_function_declarator KR_parameter_list_opt with_clause_opt compound_statement  */
#line 3612 "Parser/parser.yy"
                {
			rebindForall( (yyvsp[-4].decl), (yyvsp[-3].decl) );
			(yyval.decl) = (yyvsp[-3].decl)->addOldDeclList( (yyvsp[-2].decl) )->addFunctionBody( (yyvsp[0].stmt), (yyvsp[-1].expr) )->addType( (yyvsp[-4].decl) );
		}
#line 15272 "Parser/parser.cc"
    break;

  case 876: /* function_definition: type_qualifier_list KR_function_declarator KR_parameter_list_opt with_clause_opt compound_statement  */
#line 3618 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-3].decl)->addOldDeclList( (yyvsp[-2].decl) )->addFunctionBody( (yyvsp[0].stmt), (yyvsp[-1].expr) )->addQualifiers( (yyvsp[-4].decl) ); }
#line 15278 "Parser/parser.cc"
    break;

  case 877: /* function_definition: declaration_qualifier_list KR_function_declarator KR_parameter_list_opt with_clause_opt compound_statement  */
#line 3621 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-3].decl)->addOldDeclList( (yyvsp[-2].decl) )->addFunctionBody( (yyvsp[0].stmt), (yyvsp[-1].expr) )->addQualifiers( (yyvsp[-4].decl) ); }
#line 15284 "Parser/parser.cc"
    break;

  case 878: /* function_definition: declaration_qualifier_list type_qualifier_list KR_function_declarator KR_parameter_list_opt with_clause_opt compound_statement  */
#line 3624 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-3].decl)->addOldDeclList( (yyvsp[-2].decl) )->addFunctionBody( (yyvsp[0].stmt), (yyvsp[-1].expr) )->addQualifiers( (yyvsp[-4].decl) )->addQualifiers( (yyvsp[-5].decl) ); }
#line 15290 "Parser/parser.cc"
    break;

  case 883: /* subrange: constant_expression '~' constant_expression  */
#line 3636 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( new ast::RangeExpr( (yyloc), maybeMoveBuild( (yyvsp[-2].expr) ), maybeMoveBuild( (yyvsp[0].expr) ) ) ); }
#line 15296 "Parser/parser.cc"
    break;

  case 884: /* asm_name_opt: %empty  */
#line 3643 "Parser/parser.yy"
                { (yyval.decl) = nullptr; }
#line 15302 "Parser/parser.cc"
    break;

  case 885: /* asm_name_opt: ASM '(' string_literal ')' attribute_list_opt  */
#line 3645 "Parser/parser.yy"
                {
			DeclarationNode * name = new DeclarationNode();
			name->asmName = maybeMoveBuild( (yyvsp[-2].expr) );
			(yyval.decl) = name->addQualifiers( (yyvsp[0].decl) );
		}
#line 15312 "Parser/parser.cc"
    break;

  case 886: /* attribute_list_opt: %empty  */
#line 3656 "Parser/parser.yy"
                { (yyval.decl) = nullptr; }
#line 15318 "Parser/parser.cc"
    break;

  case 889: /* attribute_list: attribute_list attribute  */
#line 3663 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addQualifiers( (yyvsp[-1].decl) ); }
#line 15324 "Parser/parser.cc"
    break;

  case 890: /* attribute: ATTRIBUTE '(' '(' attribute_name_list ')' ')'  */
#line 3668 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-2].decl); }
#line 15330 "Parser/parser.cc"
    break;

  case 891: /* attribute: ATTRIBUTE '(' attribute_name_list ')'  */
#line 3670 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl); }
#line 15336 "Parser/parser.cc"
    break;

  case 892: /* attribute: ATTR attribute_name_list ']'  */
#line 3672 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl); }
#line 15342 "Parser/parser.cc"
    break;

  case 893: /* attribute: C23_ATTRIBUTE  */
#line 3674 "Parser/parser.yy"
                { (yyval.decl) = DeclarationNode::newAttribute( (yyvsp[0].tok) ); }
#line 15348 "Parser/parser.cc"
    break;

  case 895: /* attribute_name_list: attribute_name_list ',' attribute_name  */
#line 3680 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addQualifiers( (yyvsp[-2].decl) ); }
#line 15354 "Parser/parser.cc"
    break;

  case 896: /* attribute_name: %empty  */
#line 3685 "Parser/parser.yy"
                { (yyval.decl) = nullptr; }
#line 15360 "Parser/parser.cc"
    break;

  case 897: /* attribute_name: attr_name  */
#line 3687 "Parser/parser.yy"
                { (yyval.decl) = DeclarationNode::newAttribute( (yyvsp[0].tok) ); }
#line 15366 "Parser/parser.cc"
    break;

  case 898: /* attribute_name: attr_name '(' argument_expression_list_opt ')'  */
#line 3689 "Parser/parser.yy"
                { (yyval.decl) = DeclarationNode::newAttribute( (yyvsp[-3].tok), (yyvsp[-1].expr) ); }
#line 15372 "Parser/parser.cc"
    break;

  case 900: /* attr_name: FALLTHROUGH  */
#line 3695 "Parser/parser.yy"
                { (yyval.tok) = Token{ new string( "fallthrough" ), { nullptr, -1 } }; }
#line 15378 "Parser/parser.cc"
    break;

  case 901: /* attr_name: CONST  */
#line 3697 "Parser/parser.yy"
                { (yyval.tok) = Token{ new string( "__const__" ), { nullptr, -1 } }; }
#line 15384 "Parser/parser.cc"
    break;

  case 902: /* paren_identifier: identifier_at  */
#line 3732 "Parser/parser.yy"
                { (yyval.decl) = setNameLoc( DeclarationNode::newName( (yyvsp[0].tok) ), (yylsp[0]) ); }
#line 15390 "Parser/parser.cc"
    break;

  case 903: /* paren_identifier: '?' identifier  */
#line 3735 "Parser/parser.yy"
                { (yyval.decl) = setNameLoc( DeclarationNode::newName( (yyvsp[0].tok) ), (yylsp[0]) ); }
#line 15396 "Parser/parser.cc"
    break;

  case 904: /* paren_identifier: '(' paren_identifier ')'  */
#line 3737 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl); }
#line 15402 "Parser/parser.cc"
    break;

  case 905: /* variable_declarator: paren_identifier attribute_list_opt  */
#line 3742 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl)->addQualifiers( (yyvsp[0].decl) ); }
#line 15408 "Parser/parser.cc"
    break;

  case 907: /* variable_declarator: variable_array attribute_list_opt  */
#line 3745 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl)->addQualifiers( (yyvsp[0].decl) ); }
#line 15414 "Parser/parser.cc"
    break;

  case 908: /* variable_declarator: variable_function attribute_list_opt  */
#line 3747 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl)->addQualifiers( (yyvsp[0].decl) ); }
#line 15420 "Parser/parser.cc"
    break;

  case 909: /* variable_ptr: ptrref_operator variable_declarator  */
#line 3752 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addPointer( DeclarationNode::newPointer( nullptr, (yyvsp[-1].oper) ) ); }
#line 15426 "Parser/parser.cc"
    break;

  case 910: /* variable_ptr: ptrref_operator attribute_list variable_declarator  */
#line 3754 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addPointer( DeclarationNode::newPointer( nullptr, (yyvsp[-2].oper) ) )->addQualifiers( (yyvsp[-1].decl) ); }
#line 15432 "Parser/parser.cc"
    break;

  case 911: /* variable_ptr: ptrref_operator type_qualifier_list variable_declarator  */
#line 3756 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addPointer( DeclarationNode::newPointer( (yyvsp[-1].decl), (yyvsp[-2].oper) ) ); }
#line 15438 "Parser/parser.cc"
    break;

  case 912: /* variable_ptr: '(' variable_ptr ')' attribute_list_opt  */
#line 3758 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-2].decl)->addQualifiers( (yyvsp[0].decl) ); }
#line 15444 "Parser/parser.cc"
    break;

  case 913: /* variable_ptr: '(' attribute_list variable_ptr ')' attribute_list_opt  */
#line 3760 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-2].decl)->addQualifiers( (yyvsp[-3].decl) )->addQualifiers( (yyvsp[0].decl) ); }
#line 15450 "Parser/parser.cc"
    break;

  case 914: /* variable_array: paren_identifier array_dimension  */
#line 3765 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl)->addArray( (yyvsp[0].decl) ); }
#line 15456 "Parser/parser.cc"
    break;

  case 915: /* variable_array: '(' variable_ptr ')' array_dimension  */
#line 3767 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-2].decl)->addArray( (yyvsp[0].decl) ); }
#line 15462 "Parser/parser.cc"
    break;

  case 916: /* variable_array: '(' attribute_list variable_ptr ')' array_dimension  */
#line 3769 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-2].decl)->addQualifiers( (yyvsp[-3].decl) )->addArray( (yyvsp[0].decl) ); }
#line 15468 "Parser/parser.cc"
    break;

  case 917: /* variable_array: '(' variable_array ')' multi_array_dimension  */
#line 3771 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-2].decl)->addArray( (yyvsp[0].decl) ); }
#line 15474 "Parser/parser.cc"
    break;

  case 918: /* variable_array: '(' attribute_list variable_array ')' multi_array_dimension  */
#line 3773 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-2].decl)->addQualifiers( (yyvsp[-3].decl) )->addArray( (yyvsp[0].decl) ); }
#line 15480 "Parser/parser.cc"
    break;

  case 919: /* variable_array: '(' variable_array ')'  */
#line 3775 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl); }
#line 15486 "Parser/parser.cc"
    break;

  case 920: /* variable_array: '(' attribute_list variable_array ')'  */
#line 3777 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl)->addQualifiers( (yyvsp[-2].decl) ); }
#line 15492 "Parser/parser.cc"
    break;

  case 921: /* variable_function: '(' variable_ptr ')' '(' parameter_list_ellipsis_opt ')'  */
#line 3782 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-4].decl)->addParamList( (yyvsp[-1].decl) ); }
#line 15498 "Parser/parser.cc"
    break;

  case 922: /* variable_function: '(' attribute_list variable_ptr ')' '(' parameter_list_ellipsis_opt ')'  */
#line 3784 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-4].decl)->addQualifiers( (yyvsp[-5].decl) )->addParamList( (yyvsp[-1].decl) ); }
#line 15504 "Parser/parser.cc"
    break;

  case 923: /* variable_function: '(' variable_function ')'  */
#line 3786 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl); }
#line 15510 "Parser/parser.cc"
    break;

  case 924: /* variable_function: '(' attribute_list variable_function ')'  */
#line 3788 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl)->addQualifiers( (yyvsp[-2].decl) ); }
#line 15516 "Parser/parser.cc"
    break;

  case 925: /* function_declarator: function_no_ptr attribute_list_opt  */
#line 3797 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl)->addQualifiers( (yyvsp[0].decl) ); }
#line 15522 "Parser/parser.cc"
    break;

  case 927: /* function_declarator: function_array attribute_list_opt  */
#line 3800 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl)->addQualifiers( (yyvsp[0].decl) ); }
#line 15528 "Parser/parser.cc"
    break;

  case 928: /* function_no_ptr: paren_identifier '(' parameter_list_ellipsis_opt ')'  */
#line 3805 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-3].decl)->addParamList( (yyvsp[-1].decl) ); }
#line 15534 "Parser/parser.cc"
    break;

  case 929: /* function_no_ptr: '(' function_ptr ')' '(' parameter_list_ellipsis_opt ')'  */
#line 3807 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-4].decl)->addParamList( (yyvsp[-1].decl) ); }
#line 15540 "Parser/parser.cc"
    break;

  case 930: /* function_no_ptr: '(' attribute_list function_ptr ')' '(' parameter_list_ellipsis_opt ')'  */
#line 3809 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-4].decl)->addQualifiers( (yyvsp[-5].decl) )->addParamList( (yyvsp[-1].decl) ); }
#line 15546 "Parser/parser.cc"
    break;

  case 931: /* function_no_ptr: '(' function_no_ptr ')'  */
#line 3811 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl); }
#line 15552 "Parser/parser.cc"
    break;

  case 932: /* function_no_ptr: '(' attribute_list function_no_ptr ')'  */
#line 3813 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl)->addQualifiers( (yyvsp[-2].decl) ); }
#line 15558 "Parser/parser.cc"
    break;

  case 933: /* function_ptr: ptrref_operator function_declarator  */
#line 3818 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addPointer( DeclarationNode::newPointer( nullptr, (yyvsp[-1].oper) ) ); }
#line 15564 "Parser/parser.cc"
    break;

  case 934: /* function_ptr: ptrref_operator attribute_list function_declarator  */
#line 3820 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addPointer( DeclarationNode::newPointer( nullptr, (yyvsp[-2].oper) ) )->addQualifiers( (yyvsp[-1].decl) ); }
#line 15570 "Parser/parser.cc"
    break;

  case 935: /* function_ptr: ptrref_operator type_qualifier_list function_declarator  */
#line 3822 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addPointer( DeclarationNode::newPointer( (yyvsp[-1].decl), (yyvsp[-2].oper) ) ); }
#line 15576 "Parser/parser.cc"
    break;

  case 936: /* function_ptr: '(' function_ptr ')' attribute_list_opt  */
#line 3824 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-2].decl)->addQualifiers( (yyvsp[0].decl) ); }
#line 15582 "Parser/parser.cc"
    break;

  case 937: /* function_ptr: '(' attribute_list function_ptr ')' attribute_list_opt  */
#line 3826 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-2].decl)->addQualifiers( (yyvsp[-3].decl) )->addQualifiers( (yyvsp[0].decl) ); }
#line 15588 "Parser/parser.cc"
    break;

  case 938: /* function_array: '(' function_ptr ')' array_dimension  */
#line 3831 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-2].decl)->addArray( (yyvsp[0].decl) ); }
#line 15594 "Parser/parser.cc"
    break;

  case 939: /* function_array: '(' attribute_list function_ptr ')' array_dimension  */
#line 3833 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-2].decl)->addQualifiers( (yyvsp[-3].decl) )->addArray( (yyvsp[0].decl) ); }
#line 15600 "Parser/parser.cc"
    break;

  case 940: /* function_array: '(' function_array ')' multi_array_dimension  */
#line 3835 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-2].decl)->addArray( (yyvsp[0].decl) ); }
#line 15606 "Parser/parser.cc"
    break;

  case 941: /* function_array: '(' attribute_list function_array ')' multi_array_dimension  */
#line 3837 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-2].decl)->addQualifiers( (yyvsp[-3].decl) )->addArray( (yyvsp[0].decl) ); }
#line 15612 "Parser/parser.cc"
    break;

  case 942: /* function_array: '(' function_array ')'  */
#line 3839 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl); }
#line 15618 "Parser/parser.cc"
    break;

  case 943: /* function_array: '(' attribute_list function_array ')'  */
#line 3841 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl)->addQualifiers( (yyvsp[-2].decl) ); }
#line 15624 "Parser/parser.cc"
    break;

  case 947: /* KR_function_no_ptr: paren_identifier '(' identifier_list ')'  */
#line 3859 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-3].decl)->addIdList( (yyvsp[-1].decl) ); }
#line 15630 "Parser/parser.cc"
    break;

  case 948: /* KR_function_no_ptr: '(' KR_function_ptr ')' '(' parameter_list_ellipsis_opt ')'  */
#line 3861 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-4].decl)->addParamList( (yyvsp[-1].decl) ); }
#line 15636 "Parser/parser.cc"
    break;

  case 949: /* KR_function_no_ptr: '(' attribute_list KR_function_ptr ')' '(' parameter_list_ellipsis_opt ')'  */
#line 3863 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-4].decl)->addQualifiers( (yyvsp[-5].decl) )->addParamList( (yyvsp[-1].decl) ); }
#line 15642 "Parser/parser.cc"
    break;

  case 950: /* KR_function_no_ptr: '(' KR_function_no_ptr ')'  */
#line 3865 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl); }
#line 15648 "Parser/parser.cc"
    break;

  case 951: /* KR_function_no_ptr: '(' attribute_list KR_function_no_ptr ')'  */
#line 3867 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl)->addQualifiers( (yyvsp[-2].decl) ); }
#line 15654 "Parser/parser.cc"
    break;

  case 952: /* KR_function_ptr: ptrref_operator KR_function_declarator  */
#line 3872 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addPointer( DeclarationNode::newPointer( nullptr, (yyvsp[-1].oper) ) ); }
#line 15660 "Parser/parser.cc"
    break;

  case 953: /* KR_function_ptr: ptrref_operator attribute_list KR_function_declarator  */
#line 3874 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addPointer( DeclarationNode::newPointer( nullptr, (yyvsp[-2].oper) ) )->addQualifiers( (yyvsp[-1].decl) ); }
#line 15666 "Parser/parser.cc"
    break;

  case 954: /* KR_function_ptr: ptrref_operator type_qualifier_list KR_function_declarator  */
#line 3876 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addPointer( DeclarationNode::newPointer( (yyvsp[-1].decl), (yyvsp[-2].oper) ) ); }
#line 15672 "Parser/parser.cc"
    break;

  case 955: /* KR_function_ptr: '(' KR_function_ptr ')'  */
#line 3878 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl); }
#line 15678 "Parser/parser.cc"
    break;

  case 956: /* KR_function_ptr: '(' attribute_list KR_function_ptr ')'  */
#line 3880 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl)->addQualifiers( (yyvsp[-2].decl) ); }
#line 15684 "Parser/parser.cc"
    break;

  case 957: /* KR_function_array: '(' KR_function_ptr ')' array_dimension  */
#line 3885 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-2].decl)->addArray( (yyvsp[0].decl) ); }
#line 15690 "Parser/parser.cc"
    break;

  case 958: /* KR_function_array: '(' attribute_list KR_function_ptr ')' array_dimension  */
#line 3887 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-2].decl)->addQualifiers( (yyvsp[-3].decl) )->addArray( (yyvsp[0].decl) ); }
#line 15696 "Parser/parser.cc"
    break;

  case 959: /* KR_function_array: '(' KR_function_array ')' multi_array_dimension  */
#line 3889 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-2].decl)->addArray( (yyvsp[0].decl) ); }
#line 15702 "Parser/parser.cc"
    break;

  case 960: /* KR_function_array: '(' attribute_list KR_function_array ')' multi_array_dimension  */
#line 3891 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-2].decl)->addQualifiers( (yyvsp[-3].decl) )->addArray( (yyvsp[0].decl) ); }
#line 15708 "Parser/parser.cc"
    break;

  case 961: /* KR_function_array: '(' KR_function_array ')'  */
#line 3893 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl); }
#line 15714 "Parser/parser.cc"
    break;

  case 962: /* KR_function_array: '(' attribute_list KR_function_array ')'  */
#line 3895 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl)->addQualifiers( (yyvsp[-2].decl) ); }
#line 15720 "Parser/parser.cc"
    break;

  case 963: /* paren_type: typedef_name  */
#line 3907 "Parser/parser.yy"
                {
			// hide type name in enclosing scope by variable name
			typedefTable.addToEnclosingScope( *(yyvsp[0].decl)->name, IDENTIFIER, "paren_type" );
		}
#line 15729 "Parser/parser.cc"
    break;

  case 964: /* paren_type: '(' paren_type ')'  */
#line 3912 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl); }
#line 15735 "Parser/parser.cc"
    break;

  case 965: /* variable_type_redeclarator: paren_type attribute_list_opt  */
#line 3917 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl)->addQualifiers( (yyvsp[0].decl) ); }
#line 15741 "Parser/parser.cc"
    break;

  case 967: /* variable_type_redeclarator: variable_type_array attribute_list_opt  */
#line 3920 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl)->addQualifiers( (yyvsp[0].decl) ); }
#line 15747 "Parser/parser.cc"
    break;

  case 968: /* variable_type_redeclarator: variable_type_function attribute_list_opt  */
#line 3922 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl)->addQualifiers( (yyvsp[0].decl) ); }
#line 15753 "Parser/parser.cc"
    break;

  case 969: /* variable_type_ptr: ptrref_operator variable_type_redeclarator  */
#line 3927 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addPointer( DeclarationNode::newPointer( nullptr, (yyvsp[-1].oper) ) ); }
#line 15759 "Parser/parser.cc"
    break;

  case 970: /* variable_type_ptr: ptrref_operator attribute_list variable_type_redeclarator  */
#line 3929 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addPointer( DeclarationNode::newPointer( nullptr, (yyvsp[-2].oper) ) )->addQualifiers( (yyvsp[-1].decl) ); }
#line 15765 "Parser/parser.cc"
    break;

  case 971: /* variable_type_ptr: ptrref_operator type_qualifier_list variable_type_redeclarator  */
#line 3931 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addPointer( DeclarationNode::newPointer( (yyvsp[-1].decl), (yyvsp[-2].oper) ) ); }
#line 15771 "Parser/parser.cc"
    break;

  case 972: /* variable_type_ptr: '(' variable_type_ptr ')' attribute_list_opt  */
#line 3933 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-2].decl)->addQualifiers( (yyvsp[0].decl) ); }
#line 15777 "Parser/parser.cc"
    break;

  case 973: /* variable_type_ptr: '(' attribute_list variable_type_ptr ')' attribute_list_opt  */
#line 3935 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-2].decl)->addQualifiers( (yyvsp[-3].decl) )->addQualifiers( (yyvsp[0].decl) ); }
#line 15783 "Parser/parser.cc"
    break;

  case 974: /* variable_type_array: paren_type array_dimension  */
#line 3940 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl)->addArray( (yyvsp[0].decl) ); }
#line 15789 "Parser/parser.cc"
    break;

  case 975: /* variable_type_array: '(' variable_type_ptr ')' array_dimension  */
#line 3942 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-2].decl)->addArray( (yyvsp[0].decl) ); }
#line 15795 "Parser/parser.cc"
    break;

  case 976: /* variable_type_array: '(' attribute_list variable_type_ptr ')' array_dimension  */
#line 3944 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-2].decl)->addQualifiers( (yyvsp[-3].decl) )->addArray( (yyvsp[0].decl) ); }
#line 15801 "Parser/parser.cc"
    break;

  case 977: /* variable_type_array: '(' variable_type_array ')' multi_array_dimension  */
#line 3946 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-2].decl)->addArray( (yyvsp[0].decl) ); }
#line 15807 "Parser/parser.cc"
    break;

  case 978: /* variable_type_array: '(' attribute_list variable_type_array ')' multi_array_dimension  */
#line 3948 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-2].decl)->addQualifiers( (yyvsp[-3].decl) )->addArray( (yyvsp[0].decl) ); }
#line 15813 "Parser/parser.cc"
    break;

  case 979: /* variable_type_array: '(' variable_type_array ')'  */
#line 3950 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl); }
#line 15819 "Parser/parser.cc"
    break;

  case 980: /* variable_type_array: '(' attribute_list variable_type_array ')'  */
#line 3952 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl)->addQualifiers( (yyvsp[-2].decl) ); }
#line 15825 "Parser/parser.cc"
    break;

  case 981: /* variable_type_function: '(' variable_type_ptr ')' '(' parameter_list_ellipsis_opt ')'  */
#line 3957 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-4].decl)->addParamList( (yyvsp[-1].decl) ); }
#line 15831 "Parser/parser.cc"
    break;

  case 982: /* variable_type_function: '(' attribute_list variable_type_ptr ')' '(' parameter_list_ellipsis_opt ')'  */
#line 3959 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-4].decl)->addQualifiers( (yyvsp[-5].decl) )->addParamList( (yyvsp[-1].decl) ); }
#line 15837 "Parser/parser.cc"
    break;

  case 983: /* variable_type_function: '(' variable_type_function ')'  */
#line 3961 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl); }
#line 15843 "Parser/parser.cc"
    break;

  case 984: /* variable_type_function: '(' attribute_list variable_type_function ')'  */
#line 3963 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl)->addQualifiers( (yyvsp[-2].decl) ); }
#line 15849 "Parser/parser.cc"
    break;

  case 985: /* function_type_redeclarator: function_type_no_ptr attribute_list_opt  */
#line 3972 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl)->addQualifiers( (yyvsp[0].decl) ); }
#line 15855 "Parser/parser.cc"
    break;

  case 987: /* function_type_redeclarator: function_type_array attribute_list_opt  */
#line 3975 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl)->addQualifiers( (yyvsp[0].decl) ); }
#line 15861 "Parser/parser.cc"
    break;

  case 988: /* function_type_no_ptr: paren_type '(' parameter_list_ellipsis_opt ')'  */
#line 3980 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-3].decl)->addParamList( (yyvsp[-1].decl) ); }
#line 15867 "Parser/parser.cc"
    break;

  case 989: /* function_type_no_ptr: '(' function_type_ptr ')' '(' parameter_list_ellipsis_opt ')'  */
#line 3982 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-4].decl)->addParamList( (yyvsp[-1].decl) ); }
#line 15873 "Parser/parser.cc"
    break;

  case 990: /* function_type_no_ptr: '(' attribute_list function_type_ptr ')' '(' parameter_list_ellipsis_opt ')'  */
#line 3984 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-4].decl)->addQualifiers( (yyvsp[-5].decl) )->addParamList( (yyvsp[-1].decl) ); }
#line 15879 "Parser/parser.cc"
    break;

  case 991: /* function_type_no_ptr: '(' function_type_no_ptr ')'  */
#line 3986 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl); }
#line 15885 "Parser/parser.cc"
    break;

  case 992: /* function_type_no_ptr: '(' attribute_list function_type_no_ptr ')'  */
#line 3988 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl)->addQualifiers( (yyvsp[-2].decl) ); }
#line 15891 "Parser/parser.cc"
    break;

  case 993: /* function_type_ptr: ptrref_operator function_type_redeclarator  */
#line 3993 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addPointer( DeclarationNode::newPointer( nullptr, (yyvsp[-1].oper) ) ); }
#line 15897 "Parser/parser.cc"
    break;

  case 994: /* function_type_ptr: ptrref_operator attribute_list function_type_redeclarator  */
#line 3995 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addPointer( DeclarationNode::newPointer( nullptr, (yyvsp[-2].oper) ) )->addQualifiers( (yyvsp[-1].decl) ); }
#line 15903 "Parser/parser.cc"
    break;

  case 995: /* function_type_ptr: ptrref_operator type_qualifier_list function_type_redeclarator  */
#line 3997 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addPointer( DeclarationNode::newPointer( (yyvsp[-1].decl), (yyvsp[-2].oper) ) ); }
#line 15909 "Parser/parser.cc"
    break;

  case 996: /* function_type_ptr: '(' function_type_ptr ')' attribute_list_opt  */
#line 3999 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-2].decl)->addQualifiers( (yyvsp[0].decl) ); }
#line 15915 "Parser/parser.cc"
    break;

  case 997: /* function_type_ptr: '(' attribute_list function_type_ptr ')' attribute_list_opt  */
#line 4001 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-2].decl)->addQualifiers( (yyvsp[-3].decl) )->addQualifiers( (yyvsp[0].decl) ); }
#line 15921 "Parser/parser.cc"
    break;

  case 998: /* function_type_array: '(' function_type_ptr ')' array_dimension  */
#line 4006 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-2].decl)->addArray( (yyvsp[0].decl) ); }
#line 15927 "Parser/parser.cc"
    break;

  case 999: /* function_type_array: '(' attribute_list function_type_ptr ')' array_dimension  */
#line 4008 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-2].decl)->addQualifiers( (yyvsp[-3].decl) )->addArray( (yyvsp[0].decl) ); }
#line 15933 "Parser/parser.cc"
    break;

  case 1000: /* function_type_array: '(' function_type_array ')' multi_array_dimension  */
#line 4010 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-2].decl)->addArray( (yyvsp[0].decl) ); }
#line 15939 "Parser/parser.cc"
    break;

  case 1001: /* function_type_array: '(' attribute_list function_type_array ')' multi_array_dimension  */
#line 4012 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-2].decl)->addQualifiers( (yyvsp[-3].decl) )->addArray( (yyvsp[0].decl) ); }
#line 15945 "Parser/parser.cc"
    break;

  case 1002: /* function_type_array: '(' function_type_array ')'  */
#line 4014 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl); }
#line 15951 "Parser/parser.cc"
    break;

  case 1003: /* function_type_array: '(' attribute_list function_type_array ')'  */
#line 4016 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl)->addQualifiers( (yyvsp[-2].decl) ); }
#line 15957 "Parser/parser.cc"
    break;

  case 1004: /* identifier_parameter_declarator: paren_identifier attribute_list_opt  */
#line 4026 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl)->addQualifiers( (yyvsp[0].decl) ); }
#line 15963 "Parser/parser.cc"
    break;

  case 1005: /* identifier_parameter_declarator: '&' MUTEX paren_identifier attribute_list_opt  */
#line 4028 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl)->addPointer( DeclarationNode::newPointer( DeclarationNode::newFromTypeData( build_type_qualifier( ast::CV::Mutex ) ),
															OperKinds::AddressOf ) )->addQualifiers( (yyvsp[0].decl) ); }
#line 15970 "Parser/parser.cc"
    break;

  case 1007: /* identifier_parameter_declarator: identifier_parameter_array attribute_list_opt  */
#line 4032 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl)->addQualifiers( (yyvsp[0].decl) ); }
#line 15976 "Parser/parser.cc"
    break;

  case 1008: /* identifier_parameter_declarator: identifier_parameter_function attribute_list_opt  */
#line 4034 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl)->addQualifiers( (yyvsp[0].decl) ); }
#line 15982 "Parser/parser.cc"
    break;

  case 1009: /* identifier_parameter_ptr: ptrref_operator identifier_parameter_declarator  */
#line 4039 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addPointer( DeclarationNode::newPointer( nullptr, (yyvsp[-1].oper) ) ); }
#line 15988 "Parser/parser.cc"
    break;

  case 1010: /* identifier_parameter_ptr: ptrref_operator attribute_list identifier_parameter_declarator  */
#line 4041 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addPointer( DeclarationNode::newPointer( nullptr, (yyvsp[-2].oper) ) )->addQualifiers( (yyvsp[-1].decl) ); }
#line 15994 "Parser/parser.cc"
    break;

  case 1011: /* identifier_parameter_ptr: ptrref_operator type_qualifier_list identifier_parameter_declarator  */
#line 4043 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addPointer( DeclarationNode::newPointer( (yyvsp[-1].decl), (yyvsp[-2].oper) ) ); }
#line 16000 "Parser/parser.cc"
    break;

  case 1012: /* identifier_parameter_ptr: '(' identifier_parameter_ptr ')' attribute_list_opt  */
#line 4045 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-2].decl)->addQualifiers( (yyvsp[0].decl) ); }
#line 16006 "Parser/parser.cc"
    break;

  case 1013: /* identifier_parameter_array: paren_identifier array_parameter_dimension  */
#line 4050 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl)->addArray( (yyvsp[0].decl) ); }
#line 16012 "Parser/parser.cc"
    break;

  case 1014: /* identifier_parameter_array: '(' identifier_parameter_ptr ')' array_dimension  */
#line 4052 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-2].decl)->addArray( (yyvsp[0].decl) ); }
#line 16018 "Parser/parser.cc"
    break;

  case 1015: /* identifier_parameter_array: '(' identifier_parameter_array ')' multi_array_dimension  */
#line 4054 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-2].decl)->addArray( (yyvsp[0].decl) ); }
#line 16024 "Parser/parser.cc"
    break;

  case 1016: /* identifier_parameter_array: '(' identifier_parameter_array ')'  */
#line 4056 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl); }
#line 16030 "Parser/parser.cc"
    break;

  case 1017: /* identifier_parameter_function: paren_identifier '(' parameter_list_ellipsis_opt ')'  */
#line 4061 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-3].decl)->addParamList( (yyvsp[-1].decl) ); }
#line 16036 "Parser/parser.cc"
    break;

  case 1018: /* identifier_parameter_function: '(' identifier_parameter_ptr ')' '(' parameter_list_ellipsis_opt ')'  */
#line 4063 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-4].decl)->addParamList( (yyvsp[-1].decl) ); }
#line 16042 "Parser/parser.cc"
    break;

  case 1019: /* identifier_parameter_function: '(' identifier_parameter_function ')'  */
#line 4065 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl); }
#line 16048 "Parser/parser.cc"
    break;

  case 1020: /* type_parameter_redeclarator: typedef_name attribute_list_opt  */
#line 4079 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl)->addQualifiers( (yyvsp[0].decl) ); }
#line 16054 "Parser/parser.cc"
    break;

  case 1021: /* type_parameter_redeclarator: '&' MUTEX typedef_name attribute_list_opt  */
#line 4081 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl)->addPointer( DeclarationNode::newPointer( DeclarationNode::newFromTypeData( build_type_qualifier( ast::CV::Mutex ) ),
															OperKinds::AddressOf ) )->addQualifiers( (yyvsp[0].decl) ); }
#line 16061 "Parser/parser.cc"
    break;

  case 1023: /* type_parameter_redeclarator: type_parameter_array attribute_list_opt  */
#line 4085 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl)->addQualifiers( (yyvsp[0].decl) ); }
#line 16067 "Parser/parser.cc"
    break;

  case 1024: /* type_parameter_redeclarator: type_parameter_function attribute_list_opt  */
#line 4087 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl)->addQualifiers( (yyvsp[0].decl) ); }
#line 16073 "Parser/parser.cc"
    break;

  case 1025: /* typedef_name: TYPEDEFname  */
#line 4092 "Parser/parser.yy"
                { (yyval.decl) = setNameLoc( DeclarationNode::newName( (yyvsp[0].tok) ), (yylsp[0]) ); }
#line 16079 "Parser/parser.cc"
    break;

  case 1026: /* typedef_name: TYPEGENname  */
#line 4094 "Parser/parser.yy"
                { (yyval.decl) = setNameLoc( DeclarationNode::newName( (yyvsp[0].tok) ), (yylsp[0]) ); }
#line 16085 "Parser/parser.cc"
    break;

  case 1027: /* type_parameter_ptr: ptrref_operator type_parameter_redeclarator  */
#line 4099 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addPointer( DeclarationNode::newPointer( nullptr, (yyvsp[-1].oper) ) ); }
#line 16091 "Parser/parser.cc"
    break;

  case 1028: /* type_parameter_ptr: ptrref_operator attribute_list type_parameter_redeclarator  */
#line 4101 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addPointer( DeclarationNode::newPointer( nullptr, (yyvsp[-2].oper) ) )->addQualifiers( (yyvsp[-1].decl) ); }
#line 16097 "Parser/parser.cc"
    break;

  case 1029: /* type_parameter_ptr: ptrref_operator type_qualifier_list type_parameter_redeclarator  */
#line 4103 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addPointer( DeclarationNode::newPointer( (yyvsp[-1].decl), (yyvsp[-2].oper) ) ); }
#line 16103 "Parser/parser.cc"
    break;

  case 1030: /* type_parameter_ptr: '(' type_parameter_ptr ')' attribute_list_opt  */
#line 4105 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-2].decl)->addQualifiers( (yyvsp[0].decl) ); }
#line 16109 "Parser/parser.cc"
    break;

  case 1031: /* type_parameter_array: typedef_name array_parameter_dimension  */
#line 4110 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl)->addArray( (yyvsp[0].decl) ); }
#line 16115 "Parser/parser.cc"
    break;

  case 1032: /* type_parameter_array: '(' type_parameter_ptr ')' array_parameter_dimension  */
#line 4112 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-2].decl)->addArray( (yyvsp[0].decl) ); }
#line 16121 "Parser/parser.cc"
    break;

  case 1033: /* type_parameter_function: typedef_name '(' parameter_list_ellipsis_opt ')'  */
#line 4117 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-3].decl)->addParamList( (yyvsp[-1].decl) ); }
#line 16127 "Parser/parser.cc"
    break;

  case 1034: /* type_parameter_function: '(' type_parameter_ptr ')' '(' parameter_list_ellipsis_opt ')'  */
#line 4119 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-4].decl)->addParamList( (yyvsp[-1].decl) ); }
#line 16133 "Parser/parser.cc"
    break;

  case 1036: /* abstract_declarator: abstract_array attribute_list_opt  */
#line 4137 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl)->addQualifiers( (yyvsp[0].decl) ); }
#line 16139 "Parser/parser.cc"
    break;

  case 1037: /* abstract_declarator: abstract_function attribute_list_opt  */
#line 4139 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl)->addQualifiers( (yyvsp[0].decl) ); }
#line 16145 "Parser/parser.cc"
    break;

  case 1038: /* abstract_ptr: ptrref_operator attribute_list_opt  */
#line 4144 "Parser/parser.yy"
                { (yyval.decl) = DeclarationNode::newPointer( nullptr, (yyvsp[-1].oper) )->addQualifiers( (yyvsp[0].decl) ); }
#line 16151 "Parser/parser.cc"
    break;

  case 1039: /* abstract_ptr: ptrref_operator type_qualifier_list  */
#line 4146 "Parser/parser.yy"
                { (yyval.decl) = DeclarationNode::newPointer( (yyvsp[0].decl), (yyvsp[-1].oper) ); }
#line 16157 "Parser/parser.cc"
    break;

  case 1040: /* abstract_ptr: ptrref_operator abstract_declarator  */
#line 4148 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addPointer( DeclarationNode::newPointer( nullptr, (yyvsp[-1].oper) ) ); }
#line 16163 "Parser/parser.cc"
    break;

  case 1041: /* abstract_ptr: ptrref_operator attribute_list abstract_declarator  */
#line 4150 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addPointer( DeclarationNode::newPointer( nullptr, (yyvsp[-2].oper) )->addQualifiers( (yyvsp[-1].decl) ) ); }
#line 16169 "Parser/parser.cc"
    break;

  case 1042: /* abstract_ptr: ptrref_operator type_qualifier_list abstract_declarator  */
#line 4152 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addPointer( DeclarationNode::newPointer( (yyvsp[-1].decl), (yyvsp[-2].oper) ) ); }
#line 16175 "Parser/parser.cc"
    break;

  case 1043: /* abstract_ptr: '(' abstract_ptr ')' attribute_list_opt  */
#line 4154 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-2].decl)->addQualifiers( (yyvsp[0].decl) ); }
#line 16181 "Parser/parser.cc"
    break;

  case 1045: /* abstract_array: '(' abstract_ptr ')' array_dimension  */
#line 4160 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-2].decl)->addArray( (yyvsp[0].decl) ); }
#line 16187 "Parser/parser.cc"
    break;

  case 1046: /* abstract_array: '(' abstract_array ')' multi_array_dimension  */
#line 4162 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-2].decl)->addArray( (yyvsp[0].decl) ); }
#line 16193 "Parser/parser.cc"
    break;

  case 1047: /* abstract_array: '(' abstract_array ')'  */
#line 4164 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl); }
#line 16199 "Parser/parser.cc"
    break;

  case 1048: /* abstract_function: '(' parameter_list_ellipsis_opt ')'  */
#line 4169 "Parser/parser.yy"
                { (yyval.decl) = DeclarationNode::newFunction( nullptr, nullptr, (yyvsp[-1].decl), nullptr ); }
#line 16205 "Parser/parser.cc"
    break;

  case 1049: /* abstract_function: '(' abstract_ptr ')' '(' parameter_list_ellipsis_opt ')'  */
#line 4171 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-4].decl)->addParamList( (yyvsp[-1].decl) ); }
#line 16211 "Parser/parser.cc"
    break;

  case 1050: /* abstract_function: '(' abstract_function ')'  */
#line 4173 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl); }
#line 16217 "Parser/parser.cc"
    break;

  case 1051: /* array_dimension: '[' ']'  */
#line 4179 "Parser/parser.yy"
                { (yyval.decl) = DeclarationNode::newArray( nullptr, nullptr, false ); }
#line 16223 "Parser/parser.cc"
    break;

  case 1052: /* array_dimension: '[' ']' multi_array_dimension  */
#line 4181 "Parser/parser.yy"
                { (yyval.decl) = DeclarationNode::newArray( nullptr, nullptr, false )->addArray( (yyvsp[0].decl) ); }
#line 16229 "Parser/parser.cc"
    break;

  case 1053: /* array_dimension: '[' assignment_expression ',' ']'  */
#line 4184 "Parser/parser.yy"
                { SemanticError( (yyloc), "New array dimension is currently unimplemented." ); (yyval.decl) = nullptr; }
#line 16235 "Parser/parser.cc"
    break;

  case 1054: /* array_dimension: '[' assignment_expression ',' comma_expression ']'  */
#line 4187 "Parser/parser.yy"
                { SemanticError( (yyloc), "New array dimension is currently unimplemented." ); (yyval.decl) = nullptr; }
#line 16241 "Parser/parser.cc"
    break;

  case 1055: /* array_dimension: '[' array_type_list ']'  */
#line 4194 "Parser/parser.yy"
                { (yyval.decl) = DeclarationNode::newArray( (yyvsp[-1].expr), nullptr, false ); }
#line 16247 "Parser/parser.cc"
    break;

  case 1057: /* array_type_list: basic_type_name  */
#line 4205 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( new ast::TypeExpr( (yyloc), maybeMoveBuildType( (yyvsp[0].decl) ) ) ); }
#line 16253 "Parser/parser.cc"
    break;

  case 1058: /* array_type_list: type_name  */
#line 4207 "Parser/parser.yy"
                { (yyval.expr) = new ExpressionNode( new ast::TypeExpr( (yyloc), maybeMoveBuildType( (yyvsp[0].type) ) ) ); }
#line 16259 "Parser/parser.cc"
    break;

  case 1060: /* array_type_list: array_type_list ',' basic_type_name  */
#line 4210 "Parser/parser.yy"
                { (yyval.expr) = (yyvsp[-2].expr)->set_last( new ExpressionNode( new ast::TypeExpr( (yyloc), maybeMoveBuildType( (yyvsp[0].decl) ) ) ) ); }
#line 16265 "Parser/parser.cc"
    break;

  case 1061: /* array_type_list: array_type_list ',' type_name  */
#line 4212 "Parser/parser.yy"
                { (yyval.expr) = (yyvsp[-2].expr)->set_last( new ExpressionNode( new ast::TypeExpr( (yyloc), maybeMoveBuildType( (yyvsp[0].type) ) ) ) ); }
#line 16271 "Parser/parser.cc"
    break;

  case 1063: /* upupeq: '~'  */
#line 4218 "Parser/parser.yy"
                { (yyval.oper) = OperKinds::LThan; }
#line 16277 "Parser/parser.cc"
    break;

  case 1064: /* upupeq: ErangeUpLe  */
#line 4220 "Parser/parser.yy"
                { (yyval.oper) = OperKinds::LEThan; }
#line 16283 "Parser/parser.cc"
    break;

  case 1065: /* multi_array_dimension: '[' assignment_expression ']'  */
#line 4225 "Parser/parser.yy"
                { (yyval.decl) = DeclarationNode::newArray( (yyvsp[-1].expr), nullptr, false ); }
#line 16289 "Parser/parser.cc"
    break;

  case 1066: /* multi_array_dimension: '[' '*' ']'  */
#line 4227 "Parser/parser.yy"
                { (yyval.decl) = DeclarationNode::newVarArray( 0 ); }
#line 16295 "Parser/parser.cc"
    break;

  case 1067: /* multi_array_dimension: multi_array_dimension '[' assignment_expression ']'  */
#line 4229 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-3].decl)->addArray( DeclarationNode::newArray( (yyvsp[-1].expr), nullptr, false ) ); }
#line 16301 "Parser/parser.cc"
    break;

  case 1068: /* multi_array_dimension: multi_array_dimension '[' '*' ']'  */
#line 4231 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-3].decl)->addArray( DeclarationNode::newVarArray( 0 ) ); }
#line 16307 "Parser/parser.cc"
    break;

  case 1069: /* abstract_parameter_declarator_opt: %empty  */
#line 4265 "Parser/parser.yy"
                { (yyval.decl) = nullptr; }
#line 16313 "Parser/parser.cc"
    break;

  case 1072: /* abstract_parameter_declarator: '&' MUTEX attribute_list_opt  */
#line 4272 "Parser/parser.yy"
                { (yyval.decl) = DeclarationNode::newPointer( DeclarationNode::newFromTypeData( build_type_qualifier( ast::CV::Mutex ) ),
											OperKinds::AddressOf )->addQualifiers( (yyvsp[0].decl) ); }
#line 16320 "Parser/parser.cc"
    break;

  case 1073: /* abstract_parameter_declarator: abstract_parameter_array attribute_list_opt  */
#line 4275 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl)->addQualifiers( (yyvsp[0].decl) ); }
#line 16326 "Parser/parser.cc"
    break;

  case 1074: /* abstract_parameter_declarator: abstract_parameter_function attribute_list_opt  */
#line 4277 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl)->addQualifiers( (yyvsp[0].decl) ); }
#line 16332 "Parser/parser.cc"
    break;

  case 1075: /* abstract_parameter_ptr: ptrref_operator attribute_list_opt  */
#line 4282 "Parser/parser.yy"
                { (yyval.decl) = DeclarationNode::newPointer( nullptr, (yyvsp[-1].oper) )->addQualifiers( (yyvsp[0].decl) ); }
#line 16338 "Parser/parser.cc"
    break;

  case 1076: /* abstract_parameter_ptr: ptrref_operator type_qualifier_list  */
#line 4284 "Parser/parser.yy"
                { (yyval.decl) = DeclarationNode::newPointer( (yyvsp[0].decl), (yyvsp[-1].oper) ); }
#line 16344 "Parser/parser.cc"
    break;

  case 1077: /* abstract_parameter_ptr: ptrref_operator abstract_parameter_declarator  */
#line 4286 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addPointer( DeclarationNode::newPointer( nullptr, (yyvsp[-1].oper) ) ); }
#line 16350 "Parser/parser.cc"
    break;

  case 1078: /* abstract_parameter_ptr: ptrref_operator type_qualifier_list abstract_parameter_declarator  */
#line 4288 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addPointer( DeclarationNode::newPointer( (yyvsp[-1].decl), (yyvsp[-2].oper) ) ); }
#line 16356 "Parser/parser.cc"
    break;

  case 1079: /* abstract_parameter_ptr: '(' abstract_parameter_ptr ')' attribute_list_opt  */
#line 4290 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-2].decl)->addQualifiers( (yyvsp[0].decl) ); }
#line 16362 "Parser/parser.cc"
    break;

  case 1081: /* abstract_parameter_array: '(' abstract_parameter_ptr ')' array_parameter_dimension  */
#line 4296 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-2].decl)->addArray( (yyvsp[0].decl) ); }
#line 16368 "Parser/parser.cc"
    break;

  case 1082: /* abstract_parameter_array: '(' abstract_parameter_array ')' multi_array_dimension  */
#line 4298 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-2].decl)->addArray( (yyvsp[0].decl) ); }
#line 16374 "Parser/parser.cc"
    break;

  case 1083: /* abstract_parameter_array: '(' abstract_parameter_array ')'  */
#line 4300 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl); }
#line 16380 "Parser/parser.cc"
    break;

  case 1084: /* abstract_parameter_function: '(' parameter_list_ellipsis_opt ')'  */
#line 4305 "Parser/parser.yy"
                { (yyval.decl) = DeclarationNode::newFunction( nullptr, nullptr, (yyvsp[-1].decl), nullptr ); }
#line 16386 "Parser/parser.cc"
    break;

  case 1085: /* abstract_parameter_function: '(' abstract_parameter_ptr ')' '(' parameter_list_ellipsis_opt ')'  */
#line 4307 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-4].decl)->addParamList( (yyvsp[-1].decl) ); }
#line 16392 "Parser/parser.cc"
    break;

  case 1086: /* abstract_parameter_function: '(' abstract_parameter_function ')'  */
#line 4309 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl); }
#line 16398 "Parser/parser.cc"
    break;

  case 1088: /* array_parameter_dimension: array_parameter_1st_dimension multi_array_dimension  */
#line 4316 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl)->addArray( (yyvsp[0].decl) ); }
#line 16404 "Parser/parser.cc"
    break;

  case 1090: /* array_parameter_1st_dimension: '[' ']'  */
#line 4327 "Parser/parser.yy"
                { (yyval.decl) = DeclarationNode::newArray( nullptr, nullptr, false ); }
#line 16410 "Parser/parser.cc"
    break;

  case 1091: /* array_parameter_1st_dimension: '[' push type_qualifier_list '*' pop ']'  */
#line 4330 "Parser/parser.yy"
                { (yyval.decl) = DeclarationNode::newVarArray( (yyvsp[-3].decl) ); }
#line 16416 "Parser/parser.cc"
    break;

  case 1092: /* array_parameter_1st_dimension: '[' push type_qualifier_list pop ']'  */
#line 4332 "Parser/parser.yy"
                { (yyval.decl) = DeclarationNode::newArray( nullptr, (yyvsp[-2].decl), false ); }
#line 16422 "Parser/parser.cc"
    break;

  case 1093: /* array_parameter_1st_dimension: '[' push type_qualifier_list assignment_expression pop ']'  */
#line 4335 "Parser/parser.yy"
                { (yyval.decl) = DeclarationNode::newArray( (yyvsp[-2].expr), (yyvsp[-3].decl), false ); }
#line 16428 "Parser/parser.cc"
    break;

  case 1094: /* array_parameter_1st_dimension: '[' push STATIC type_qualifier_list_opt assignment_expression pop ']'  */
#line 4337 "Parser/parser.yy"
                { (yyval.decl) = DeclarationNode::newArray( (yyvsp[-2].expr), (yyvsp[-3].decl), true ); }
#line 16434 "Parser/parser.cc"
    break;

  case 1095: /* array_parameter_1st_dimension: '[' push type_qualifier_list STATIC assignment_expression pop ']'  */
#line 4339 "Parser/parser.yy"
                { (yyval.decl) = DeclarationNode::newArray( (yyvsp[-2].expr), (yyvsp[-4].decl), true ); }
#line 16440 "Parser/parser.cc"
    break;

  case 1097: /* variable_abstract_declarator: variable_abstract_array attribute_list_opt  */
#line 4354 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl)->addQualifiers( (yyvsp[0].decl) ); }
#line 16446 "Parser/parser.cc"
    break;

  case 1098: /* variable_abstract_declarator: variable_abstract_function attribute_list_opt  */
#line 4356 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl)->addQualifiers( (yyvsp[0].decl) ); }
#line 16452 "Parser/parser.cc"
    break;

  case 1099: /* variable_abstract_ptr: ptrref_operator attribute_list_opt  */
#line 4361 "Parser/parser.yy"
                { (yyval.decl) = DeclarationNode::newPointer( nullptr, (yyvsp[-1].oper) )->addQualifiers( (yyvsp[0].decl) ); }
#line 16458 "Parser/parser.cc"
    break;

  case 1100: /* variable_abstract_ptr: ptrref_operator type_qualifier_list  */
#line 4363 "Parser/parser.yy"
                { (yyval.decl) = DeclarationNode::newPointer( (yyvsp[0].decl), (yyvsp[-1].oper) ); }
#line 16464 "Parser/parser.cc"
    break;

  case 1101: /* variable_abstract_ptr: ptrref_operator variable_abstract_declarator  */
#line 4365 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addPointer( DeclarationNode::newPointer( nullptr, (yyvsp[-1].oper) ) ); }
#line 16470 "Parser/parser.cc"
    break;

  case 1102: /* variable_abstract_ptr: ptrref_operator type_qualifier_list variable_abstract_declarator  */
#line 4367 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addPointer( DeclarationNode::newPointer( (yyvsp[-1].decl), (yyvsp[-2].oper) ) ); }
#line 16476 "Parser/parser.cc"
    break;

  case 1103: /* variable_abstract_ptr: '(' variable_abstract_ptr ')' attribute_list_opt  */
#line 4369 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-2].decl)->addQualifiers( (yyvsp[0].decl) ); }
#line 16482 "Parser/parser.cc"
    break;

  case 1105: /* variable_abstract_array: '(' variable_abstract_ptr ')' array_dimension  */
#line 4375 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-2].decl)->addArray( (yyvsp[0].decl) ); }
#line 16488 "Parser/parser.cc"
    break;

  case 1106: /* variable_abstract_array: '(' variable_abstract_array ')' multi_array_dimension  */
#line 4377 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-2].decl)->addArray( (yyvsp[0].decl) ); }
#line 16494 "Parser/parser.cc"
    break;

  case 1107: /* variable_abstract_array: '(' variable_abstract_array ')'  */
#line 4379 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl); }
#line 16500 "Parser/parser.cc"
    break;

  case 1108: /* variable_abstract_function: '(' variable_abstract_ptr ')' '(' parameter_list_ellipsis_opt ')'  */
#line 4384 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-4].decl)->addParamList( (yyvsp[-1].decl) ); }
#line 16506 "Parser/parser.cc"
    break;

  case 1109: /* variable_abstract_function: '(' variable_abstract_function ')'  */
#line 4386 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[-1].decl); }
#line 16512 "Parser/parser.cc"
    break;

  case 1112: /* cfa_identifier_parameter_declarator_tuple: type_qualifier_list cfa_abstract_tuple  */
#line 4396 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addQualifiers( (yyvsp[-1].decl) ); }
#line 16518 "Parser/parser.cc"
    break;

  case 1115: /* cfa_identifier_parameter_declarator_no_tuple: type_qualifier_list cfa_identifier_parameter_array  */
#line 4403 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addQualifiers( (yyvsp[-1].decl) ); }
#line 16524 "Parser/parser.cc"
    break;

  case 1116: /* cfa_identifier_parameter_ptr: ptrref_operator type_specifier_nobody  */
#line 4409 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addNewPointer( DeclarationNode::newPointer( nullptr, (yyvsp[-1].oper) ) ); }
#line 16530 "Parser/parser.cc"
    break;

  case 1117: /* cfa_identifier_parameter_ptr: ptrref_operator attribute_list type_specifier_nobody  */
#line 4411 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addNewPointer( DeclarationNode::newPointer( nullptr, (yyvsp[-2].oper) ) )->addQualifiers( (yyvsp[-1].decl) ); }
#line 16536 "Parser/parser.cc"
    break;

  case 1118: /* cfa_identifier_parameter_ptr: type_qualifier_list ptrref_operator type_specifier_nobody  */
#line 4413 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addNewPointer( DeclarationNode::newPointer( (yyvsp[-2].decl), (yyvsp[-1].oper) ) ); }
#line 16542 "Parser/parser.cc"
    break;

  case 1119: /* cfa_identifier_parameter_ptr: ptrref_operator cfa_abstract_function  */
#line 4415 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addNewPointer( DeclarationNode::newPointer( nullptr, (yyvsp[-1].oper) ) ); }
#line 16548 "Parser/parser.cc"
    break;

  case 1120: /* cfa_identifier_parameter_ptr: type_qualifier_list ptrref_operator cfa_abstract_function  */
#line 4417 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addNewPointer( DeclarationNode::newPointer( (yyvsp[-2].decl), (yyvsp[-1].oper) ) ); }
#line 16554 "Parser/parser.cc"
    break;

  case 1121: /* cfa_identifier_parameter_ptr: ptrref_operator cfa_identifier_parameter_declarator_tuple  */
#line 4419 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addNewPointer( DeclarationNode::newPointer( nullptr, (yyvsp[-1].oper) ) ); }
#line 16560 "Parser/parser.cc"
    break;

  case 1122: /* cfa_identifier_parameter_ptr: type_qualifier_list ptrref_operator cfa_identifier_parameter_declarator_tuple  */
#line 4421 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addNewPointer( DeclarationNode::newPointer( (yyvsp[-2].decl), (yyvsp[-1].oper) ) ); }
#line 16566 "Parser/parser.cc"
    break;

  case 1123: /* cfa_identifier_parameter_array: '[' ']' type_specifier_nobody  */
#line 4428 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addNewArray( DeclarationNode::newArray( nullptr, nullptr, false ) ); }
#line 16572 "Parser/parser.cc"
    break;

  case 1124: /* cfa_identifier_parameter_array: '[' ']' cfa_abstract_tuple  */
#line 4430 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addNewArray( DeclarationNode::newArray( nullptr, nullptr, false ) ); }
#line 16578 "Parser/parser.cc"
    break;

  case 1125: /* cfa_identifier_parameter_array: cfa_array_parameter_1st_dimension type_specifier_nobody  */
#line 4432 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addNewArray( (yyvsp[-1].decl) ); }
#line 16584 "Parser/parser.cc"
    break;

  case 1126: /* cfa_identifier_parameter_array: cfa_array_parameter_1st_dimension cfa_abstract_tuple  */
#line 4434 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addNewArray( (yyvsp[-1].decl) ); }
#line 16590 "Parser/parser.cc"
    break;

  case 1127: /* cfa_identifier_parameter_array: '[' ']' multi_array_dimension type_specifier_nobody  */
#line 4436 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addNewArray( (yyvsp[-1].decl) )->addNewArray( DeclarationNode::newArray( nullptr, nullptr, false ) ); }
#line 16596 "Parser/parser.cc"
    break;

  case 1128: /* cfa_identifier_parameter_array: '[' ']' multi_array_dimension cfa_abstract_tuple  */
#line 4438 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addNewArray( (yyvsp[-1].decl) )->addNewArray( DeclarationNode::newArray( nullptr, nullptr, false ) ); }
#line 16602 "Parser/parser.cc"
    break;

  case 1129: /* cfa_identifier_parameter_array: cfa_array_parameter_1st_dimension multi_array_dimension type_specifier_nobody  */
#line 4440 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addNewArray( (yyvsp[-1].decl) )->addNewArray( (yyvsp[-2].decl) ); }
#line 16608 "Parser/parser.cc"
    break;

  case 1130: /* cfa_identifier_parameter_array: cfa_array_parameter_1st_dimension multi_array_dimension cfa_abstract_tuple  */
#line 4442 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addNewArray( (yyvsp[-1].decl) )->addNewArray( (yyvsp[-2].decl) ); }
#line 16614 "Parser/parser.cc"
    break;

  case 1131: /* cfa_identifier_parameter_array: multi_array_dimension type_specifier_nobody  */
#line 4444 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addNewArray( (yyvsp[-1].decl) ); }
#line 16620 "Parser/parser.cc"
    break;

  case 1132: /* cfa_identifier_parameter_array: multi_array_dimension cfa_abstract_tuple  */
#line 4446 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addNewArray( (yyvsp[-1].decl) ); }
#line 16626 "Parser/parser.cc"
    break;

  case 1133: /* cfa_identifier_parameter_array: '[' ']' cfa_identifier_parameter_ptr  */
#line 4449 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addNewArray( DeclarationNode::newArray( nullptr, nullptr, false ) ); }
#line 16632 "Parser/parser.cc"
    break;

  case 1134: /* cfa_identifier_parameter_array: cfa_array_parameter_1st_dimension cfa_identifier_parameter_ptr  */
#line 4451 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addNewArray( (yyvsp[-1].decl) ); }
#line 16638 "Parser/parser.cc"
    break;

  case 1135: /* cfa_identifier_parameter_array: '[' ']' multi_array_dimension cfa_identifier_parameter_ptr  */
#line 4453 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addNewArray( (yyvsp[-1].decl) )->addNewArray( DeclarationNode::newArray( nullptr, nullptr, false ) ); }
#line 16644 "Parser/parser.cc"
    break;

  case 1136: /* cfa_identifier_parameter_array: cfa_array_parameter_1st_dimension multi_array_dimension cfa_identifier_parameter_ptr  */
#line 4455 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addNewArray( (yyvsp[-1].decl) )->addNewArray( (yyvsp[-2].decl) ); }
#line 16650 "Parser/parser.cc"
    break;

  case 1137: /* cfa_identifier_parameter_array: multi_array_dimension cfa_identifier_parameter_ptr  */
#line 4457 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addNewArray( (yyvsp[-1].decl) ); }
#line 16656 "Parser/parser.cc"
    break;

  case 1138: /* cfa_array_parameter_1st_dimension: '[' type_qualifier_list '*' ']'  */
#line 4462 "Parser/parser.yy"
                { (yyval.decl) = DeclarationNode::newVarArray( (yyvsp[-2].decl) ); }
#line 16662 "Parser/parser.cc"
    break;

  case 1139: /* cfa_array_parameter_1st_dimension: '[' type_qualifier_list assignment_expression ']'  */
#line 4464 "Parser/parser.yy"
                { (yyval.decl) = DeclarationNode::newArray( (yyvsp[-1].expr), (yyvsp[-2].decl), false ); }
#line 16668 "Parser/parser.cc"
    break;

  case 1140: /* cfa_array_parameter_1st_dimension: '[' declaration_qualifier_list assignment_expression ']'  */
#line 4469 "Parser/parser.yy"
                { (yyval.decl) = DeclarationNode::newArray( (yyvsp[-1].expr), (yyvsp[-2].decl), true ); }
#line 16674 "Parser/parser.cc"
    break;

  case 1141: /* cfa_array_parameter_1st_dimension: '[' declaration_qualifier_list type_qualifier_list assignment_expression ']'  */
#line 4471 "Parser/parser.yy"
                { (yyval.decl) = DeclarationNode::newArray( (yyvsp[-1].expr), (yyvsp[-2].decl)->addQualifiers( (yyvsp[-3].decl) ), true ); }
#line 16680 "Parser/parser.cc"
    break;

  case 1143: /* cfa_abstract_declarator_tuple: type_qualifier_list cfa_abstract_tuple  */
#line 4498 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addQualifiers( (yyvsp[-1].decl) ); }
#line 16686 "Parser/parser.cc"
    break;

  case 1147: /* cfa_abstract_ptr: ptrref_operator type_specifier  */
#line 4509 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addNewPointer( DeclarationNode::newPointer( nullptr, (yyvsp[-1].oper) ) ); }
#line 16692 "Parser/parser.cc"
    break;

  case 1148: /* cfa_abstract_ptr: ptrref_operator attribute_list type_specifier  */
#line 4511 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addNewPointer( DeclarationNode::newPointer( nullptr, (yyvsp[-2].oper) ) )->addQualifiers( (yyvsp[-1].decl) ); }
#line 16698 "Parser/parser.cc"
    break;

  case 1149: /* cfa_abstract_ptr: type_qualifier_list ptrref_operator type_specifier  */
#line 4513 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addNewPointer( DeclarationNode::newPointer( (yyvsp[-2].decl), (yyvsp[-1].oper) ) ); }
#line 16704 "Parser/parser.cc"
    break;

  case 1150: /* cfa_abstract_ptr: ptrref_operator cfa_abstract_function  */
#line 4515 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addNewPointer( DeclarationNode::newPointer( nullptr, (yyvsp[-1].oper) ) ); }
#line 16710 "Parser/parser.cc"
    break;

  case 1151: /* cfa_abstract_ptr: type_qualifier_list ptrref_operator cfa_abstract_function  */
#line 4517 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addNewPointer( DeclarationNode::newPointer( (yyvsp[-2].decl), (yyvsp[-1].oper) ) ); }
#line 16716 "Parser/parser.cc"
    break;

  case 1152: /* cfa_abstract_ptr: ptrref_operator cfa_abstract_declarator_tuple  */
#line 4519 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addNewPointer( DeclarationNode::newPointer( nullptr, (yyvsp[-1].oper) ) ); }
#line 16722 "Parser/parser.cc"
    break;

  case 1153: /* cfa_abstract_ptr: type_qualifier_list ptrref_operator cfa_abstract_declarator_tuple  */
#line 4521 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addNewPointer( DeclarationNode::newPointer( (yyvsp[-2].decl), (yyvsp[-1].oper) ) ); }
#line 16728 "Parser/parser.cc"
    break;

  case 1154: /* cfa_abstract_array: '[' ']' type_specifier  */
#line 4528 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addNewArray( DeclarationNode::newArray( nullptr, nullptr, false ) ); }
#line 16734 "Parser/parser.cc"
    break;

  case 1155: /* cfa_abstract_array: '[' ']' multi_array_dimension type_specifier  */
#line 4530 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addNewArray( (yyvsp[-1].decl) )->addNewArray( DeclarationNode::newArray( nullptr, nullptr, false ) ); }
#line 16740 "Parser/parser.cc"
    break;

  case 1156: /* cfa_abstract_array: multi_array_dimension type_specifier  */
#line 4532 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addNewArray( (yyvsp[-1].decl) ); }
#line 16746 "Parser/parser.cc"
    break;

  case 1157: /* cfa_abstract_array: '[' ']' cfa_abstract_ptr  */
#line 4534 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addNewArray( DeclarationNode::newArray( nullptr, nullptr, false ) ); }
#line 16752 "Parser/parser.cc"
    break;

  case 1158: /* cfa_abstract_array: '[' ']' multi_array_dimension cfa_abstract_ptr  */
#line 4536 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addNewArray( (yyvsp[-1].decl) )->addNewArray( DeclarationNode::newArray( nullptr, nullptr, false ) ); }
#line 16758 "Parser/parser.cc"
    break;

  case 1159: /* cfa_abstract_array: multi_array_dimension cfa_abstract_ptr  */
#line 4538 "Parser/parser.yy"
                { (yyval.decl) = (yyvsp[0].decl)->addNewArray( (yyvsp[-1].decl) ); }
#line 16764 "Parser/parser.cc"
    break;

  case 1160: /* cfa_abstract_tuple: '[' cfa_abstract_parameter_list ']'  */
#line 4543 "Parser/parser.yy"
                { (yyval.decl) = DeclarationNode::newTuple( (yyvsp[-1].decl) ); }
#line 16770 "Parser/parser.cc"
    break;

  case 1161: /* cfa_abstract_tuple: '[' type_specifier_nobody ELLIPSIS ']'  */
#line 4545 "Parser/parser.yy"
                { SemanticError( (yyloc), "Tuple array currently unimplemented." ); (yyval.decl) = nullptr; }
#line 16776 "Parser/parser.cc"
    break;

  case 1162: /* cfa_abstract_tuple: '[' type_specifier_nobody ELLIPSIS constant_expression ']'  */
#line 4547 "Parser/parser.yy"
                { SemanticError( (yyloc), "Tuple array currently unimplemented." ); (yyval.decl) = nullptr; }
#line 16782 "Parser/parser.cc"
    break;

  case 1163: /* cfa_abstract_function: '[' ']' '(' cfa_parameter_list_ellipsis_opt ')'  */
#line 4552 "Parser/parser.yy"
                { (yyval.decl) = DeclarationNode::newFunction( nullptr, DeclarationNode::newTuple( nullptr ), (yyvsp[-1].decl), nullptr ); }
#line 16788 "Parser/parser.cc"
    break;

  case 1164: /* cfa_abstract_function: cfa_abstract_tuple '(' push cfa_parameter_list_ellipsis_opt pop ')'  */
#line 4554 "Parser/parser.yy"
                { (yyval.decl) = DeclarationNode::newFunction( nullptr, (yyvsp[-5].decl), (yyvsp[-2].decl), nullptr ); }
#line 16794 "Parser/parser.cc"
    break;

  case 1165: /* cfa_abstract_function: cfa_function_return '(' push cfa_parameter_list_ellipsis_opt pop ')'  */
#line 4556 "Parser/parser.yy"
                { (yyval.decl) = DeclarationNode::newFunction( nullptr, (yyvsp[-5].decl), (yyvsp[-2].decl), nullptr ); }
#line 16800 "Parser/parser.cc"
    break;

  case 1168: /* default_initializer_opt: %empty  */
#line 4580 "Parser/parser.yy"
                { (yyval.expr) = nullptr; }
#line 16806 "Parser/parser.cc"
    break;

  case 1169: /* default_initializer_opt: '=' assignment_expression  */
#line 4582 "Parser/parser.yy"
                { (yyval.expr) = (yyvsp[0].expr); }
#line 16812 "Parser/parser.cc"
    break;


#line 16816 "Parser/parser.cc"

      default: break;
    }
  /* User semantic actions sometimes alter yychar, and that requires
     that yytoken be updated with the new translation.  We take the
     approach of translating immediately before every use of yytoken.
     One alternative is translating here after every semantic action,
     but that translation would be missed if the semantic action invokes
     YYABORT, YYACCEPT, or YYERROR immediately after altering yychar or
     if it invokes YYBACKUP.  In the case of YYABORT or YYACCEPT, an
     incorrect destructor might then be invoked immediately.  In the
     case of YYERROR or YYBACKUP, subsequent parser actions might lead
     to an incorrect destructor call or verbose syntax error message
     before the lookahead is translated.  */
  YY_SYMBOL_PRINT ("-> $$ =", YY_CAST (yysymbol_kind_t, yyr1[yyn]), &yyval, &yyloc);

  YYPOPSTACK (yylen);
  yylen = 0;

  *++yyvsp = yyval;
  *++yylsp = yyloc;

  /* Now 'shift' the result of the reduction.  Determine what state
     that goes to, based on the state we popped back to and the rule
     number reduced by.  */
  {
    const int yylhs = yyr1[yyn] - YYNTOKENS;
    const int yyi = yypgoto[yylhs] + *yyssp;
    yystate = (0 <= yyi && yyi <= YYLAST && yycheck[yyi] == *yyssp
               ? yytable[yyi]
               : yydefgoto[yylhs]);
  }

  goto yynewstate;


/*--------------------------------------.
| yyerrlab -- here on detecting error.  |
`--------------------------------------*/
yyerrlab:
  /* Make sure we have latest lookahead translation.  See comments at
     user semantic actions for why this is necessary.  */
  yytoken = yychar == YYEMPTY ? YYSYMBOL_YYEMPTY : YYTRANSLATE (yychar);
  /* If not already recovering from an error, report this error.  */
  if (!yyerrstatus)
    {
      ++yynerrs;
      {
        yypcontext_t yyctx
          = {yyssp, yytoken, &yylloc};
        char const *yymsgp = YY_("syntax error");
        int yysyntax_error_status;
        yysyntax_error_status = yysyntax_error (&yymsg_alloc, &yymsg, &yyctx);
        if (yysyntax_error_status == 0)
          yymsgp = yymsg;
        else if (yysyntax_error_status == -1)
          {
            if (yymsg != yymsgbuf)
              YYSTACK_FREE (yymsg);
            yymsg = YY_CAST (char *,
                             YYSTACK_ALLOC (YY_CAST (YYSIZE_T, yymsg_alloc)));
            if (yymsg)
              {
                yysyntax_error_status
                  = yysyntax_error (&yymsg_alloc, &yymsg, &yyctx);
                yymsgp = yymsg;
              }
            else
              {
                yymsg = yymsgbuf;
                yymsg_alloc = sizeof yymsgbuf;
                yysyntax_error_status = YYENOMEM;
              }
          }
        yyerror (yymsgp);
        if (yysyntax_error_status == YYENOMEM)
          YYNOMEM;
      }
    }

  yyerror_range[1] = yylloc;
  if (yyerrstatus == 3)
    {
      /* If just tried and failed to reuse lookahead token after an
         error, discard it.  */

      if (yychar <= YYEOF)
        {
          /* Return failure if at end of input.  */
          if (yychar == YYEOF)
            YYABORT;
        }
      else
        {
          yydestruct ("Error: discarding",
                      yytoken, &yylval, &yylloc);
          yychar = YYEMPTY;
        }
    }

  /* Else will try to reuse lookahead token after shifting the error
     token.  */
  goto yyerrlab1;


/*---------------------------------------------------.
| yyerrorlab -- error raised explicitly by YYERROR.  |
`---------------------------------------------------*/
yyerrorlab:
  /* Pacify compilers when the user code never invokes YYERROR and the
     label yyerrorlab therefore never appears in user code.  */
  if (0)
    YYERROR;
  ++yynerrs;

  /* Do not reclaim the symbols of the rule whose action triggered
     this YYERROR.  */
  YYPOPSTACK (yylen);
  yylen = 0;
  YY_STACK_PRINT (yyss, yyssp);
  yystate = *yyssp;
  goto yyerrlab1;


/*-------------------------------------------------------------.
| yyerrlab1 -- common code for both syntax error and YYERROR.  |
`-------------------------------------------------------------*/
yyerrlab1:
  yyerrstatus = 3;      /* Each real token shifted decrements this.  */

  /* Pop stack until we find a state that shifts the error token.  */
  for (;;)
    {
      yyn = yypact[yystate];
      if (!yypact_value_is_default (yyn))
        {
          yyn += YYSYMBOL_YYerror;
          if (0 <= yyn && yyn <= YYLAST && yycheck[yyn] == YYSYMBOL_YYerror)
            {
              yyn = yytable[yyn];
              if (0 < yyn)
                break;
            }
        }

      /* Pop the current state because it cannot handle the error token.  */
      if (yyssp == yyss)
        YYABORT;

      yyerror_range[1] = *yylsp;
      yydestruct ("Error: popping",
                  YY_ACCESSING_SYMBOL (yystate), yyvsp, yylsp);
      YYPOPSTACK (1);
      yystate = *yyssp;
      YY_STACK_PRINT (yyss, yyssp);
    }

  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  *++yyvsp = yylval;
  YY_IGNORE_MAYBE_UNINITIALIZED_END

  yyerror_range[2] = yylloc;
  ++yylsp;
  YYLLOC_DEFAULT (*yylsp, yyerror_range, 2);

  /* Shift the error token.  */
  YY_SYMBOL_PRINT ("Shifting", YY_ACCESSING_SYMBOL (yyn), yyvsp, yylsp);

  yystate = yyn;
  goto yynewstate;


/*-------------------------------------.
| yyacceptlab -- YYACCEPT comes here.  |
`-------------------------------------*/
yyacceptlab:
  yyresult = 0;
  goto yyreturnlab;


/*-----------------------------------.
| yyabortlab -- YYABORT comes here.  |
`-----------------------------------*/
yyabortlab:
  yyresult = 1;
  goto yyreturnlab;


/*-----------------------------------------------------------.
| yyexhaustedlab -- YYNOMEM (memory exhaustion) comes here.  |
`-----------------------------------------------------------*/
yyexhaustedlab:
  yyerror (YY_("memory exhausted"));
  yyresult = 2;
  goto yyreturnlab;


/*----------------------------------------------------------.
| yyreturnlab -- parsing is finished, clean up and return.  |
`----------------------------------------------------------*/
yyreturnlab:
  if (yychar != YYEMPTY)
    {
      /* Make sure we have latest lookahead translation.  See comments at
         user semantic actions for why this is necessary.  */
      yytoken = YYTRANSLATE (yychar);
      yydestruct ("Cleanup: discarding lookahead",
                  yytoken, &yylval, &yylloc);
    }
  /* Do not reclaim the symbols of the rule whose action triggered
     this YYABORT or YYACCEPT.  */
  YYPOPSTACK (yylen);
  YY_STACK_PRINT (yyss, yyssp);
  while (yyssp != yyss)
    {
      yydestruct ("Cleanup: popping",
                  YY_ACCESSING_SYMBOL (+*yyssp), yyvsp, yylsp);
      YYPOPSTACK (1);
    }
#ifndef yyoverflow
  if (yyss != yyssa)
    YYSTACK_FREE (yyss);
#endif
  if (yymsg != yymsgbuf)
    YYSTACK_FREE (yymsg);
  return yyresult;
}

#line 4585 "Parser/parser.yy"


// ----end of grammar----

// Local Variables: //
// mode: c++ //
// tab-width: 4 //
// compile-command: "bison -Wcounterexamples parser.yy" //
// End: //
