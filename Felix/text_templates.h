#pragma once

namespace cpptempl
{
	CString get_template_filename(CString filename) ;
	wstring get_template_text(CString filename) ;
	CString calculate_template_filename(const CString filename) ;
	CString calculate_module_template_filename(const CString filename) ;

	// Fill in the About page template (about.html) with the version. The page is
	// shown from a temporary file, so a <base> tag pointing at template_folder
	// keeps its relative links (../images/felix_logo.png) working.
	wstring render_about_page(const wstring &template_text,
							  const wstring &version,
							  const CString &template_folder) ;
	// Render about.html and write it to the temp folder.
	// Returns the written file's path, or an empty string on failure.
	CString write_about_page(const wstring &version) ;
}
