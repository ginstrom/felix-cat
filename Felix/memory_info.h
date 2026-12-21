#pragma once

namespace mem_engine
{

class MemoryInfo
{
public:
	MemoryInfo(){}
	virtual ~MemoryInfo(){}

	virtual void set_creator_to_current_user()= 0 ;

	virtual wstring get_current_user()= 0 ;

	virtual wstring get_creator() const = 0 ;
	virtual wstring get_field() const = 0 ;
	virtual wstring get_created_on() const = 0 ;

	virtual wstring get_modified_by() const = 0 ; 
	virtual wstring get_modified_on() const = 0 ; 

	virtual wstring get_source_language() const = 0 ;
	virtual wstring get_target_language() const = 0 ;
	virtual wstring get_client() const = 0 ;
	virtual wstring get_creation_tool() const = 0 ;
	virtual wstring get_creation_tool_version() const = 0 ;
	virtual long get_count() const = 0 ;
	virtual bool is_locked() const = 0 ;
	virtual bool is_memory() const = 0 ;

	virtual void set_is_memory(bool) = 0 ;
	virtual void set_is_locked(bool) = 0 ;
	virtual void set_creator( const wstring setting ) = 0 ;
	virtual void set_field( const wstring setting ) = 0 ;
	virtual void set_created_on( const wstring setting ) = 0 ;
	virtual void set_source_language( const wstring setting ) = 0 ;
	virtual void set_target_language( const wstring setting ) = 0 ;
	virtual void set_client( const wstring setting ) = 0 ;
	virtual void set_count( const long setting ) = 0 ;
	virtual void set_locked_on( ) = 0 ;
	virtual void set_locked_off( ) = 0 ;
	virtual void set_is_memory_on() = 0 ;
	virtual void set_is_memory_off() = 0 ;
	virtual void set_creation_tool( const wstring setting )= 0 ;
	virtual void set_creation_tool_version( const wstring setting )= 0 ;

	virtual void set_modified_by(const wstring modified_by) = 0 ; 
	virtual void set_modified_on(const wstring modified_on) = 0 ; 
	virtual void set_modified_now()= 0 ;
	virtual void modified_by_current_user()= 0 ;

	//! Extra information about the memory, such as the props and notes in a TMX file's
	//! header (#21). The values are escaped text. Remote memories don't have any.
	virtual std::map<wstring, wstring> get_extra_strings() const { return std::map<wstring, wstring>() ; }
	virtual void set_extra_strings(const std::map<wstring, wstring> &) {}

};

//! Lets the save code update the header of a locked memory (#108).
//! The lock is put back when this goes out of scope, even after an error.
class unlocked_for_save
{
	MemoryInfo	&m_info ;
	const bool	m_was_locked ;

	unlocked_for_save(const unlocked_for_save &) ;
	unlocked_for_save& operator=(const unlocked_for_save &) ;
public:
	explicit unlocked_for_save(MemoryInfo &info) :
		m_info(info),
		m_was_locked(info.is_locked())
	{
		if (m_was_locked)
		{
			m_info.set_is_locked(false) ;
		}
	}
	~unlocked_for_save()
	{
		if (m_was_locked)
		{
			m_info.set_is_locked(true) ;
		}
	}
};
}
