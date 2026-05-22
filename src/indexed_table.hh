#ifndef indexed_table_hh
#define indexed_table_hh

#include <vector>
#include "solver_types.hh"

using std::vector;

namespace DQRATCheck {

	// Table indexed by Variable (1-based). Holds one entry per variable.
	template <typename T>
	class VariableIndexedTable {
		vector<T> data;
	public:
		explicit VariableIndexedTable(size_t initial_num_vars = 0)
			: data(initial_num_vars) {}

		void addVariable() { data.emplace_back(); }

		T&       operator[](Variable v)       { return data[v - 1]; }
		const T& operator[](Variable v) const { return data[v - 1]; }

		size_t num_vars() const { return data.size(); }
	};

	// Table indexed by Literal (l.x == 2*var + sign, so Min_Literal_Int == 2).
	// Indices 0 and 1 are unused padding so that operator[] is a direct lookup.
	template <typename T>
	class LiteralIndexedTable {
		vector<T> data;
	public:
		explicit LiteralIndexedTable(size_t initial_num_vars = 0)
			: data(2 + 2 * initial_num_vars) {}

		void addVariable() {
			data.emplace_back();
			data.emplace_back();
		}

		T&       operator[](Literal l)       { return data[l.x]; }
		const T& operator[](Literal l) const { return data[l.x]; }

		size_t raw_size() const { return data.size(); }
	};

}

#endif
