#include "dependency_manager_upure.hh"
#include "constraint_DB.hh"
#include "dqbf.hh"
#include <stack>

namespace DQRATCheck {

	DependencyManagerUPure::DependencyManagerUPure(DQBF& dqbf): DependencyManager(), dqbf(dqbf) {
	}

	void DependencyManagerUPure::addVariable(bool) {
		variable_dependencies.emplace_back();
		independencies_known.emplace_back();
	}	

	void DependencyManagerUPure::notifyStart() {
	};

	/*
	 * computes the variables that depend *ON* v
	 * v MUST be universal
	 */
	void DependencyManagerUPure::getDeps(Variable v) {
		if (independencies_known[v-1])
			return;
		if (dqbf.is_var_exists(v)) {
			return;
		}
		//clock_t t = clock();

		vector<bool> reachable_true = getReachable(mkLiteral(v, true));
		vector<bool> reachable_false = getReachable(mkLiteral(v, false));

		// TODO iterate over !vqtype variables only (using a next-of-type query?)
		for(int x = (v+1)*2; x <= dqbf.get_max_var()*2; x += 2) {
			Variable xvar = x / 2;
			if (dqbf.is_var_exists(xvar)) {
				if ((reachable_true[x] && reachable_false[x^1]) || (reachable_true[x^1] && reachable_false[x])) {
					//std::cout << "Found that " << solver.externalize(mkLiteral(xvar)) << "  *does*  depend on " << solver.externalize(mkLiteral(v)) << std::endl; 
				}
				else {
					// independence detected
					//std::cout << "Found that " << solver.externalize(mkLiteral(xvar)) << " does not depend on " << solver.externalize(mkLiteral(v)) << std::endl; 
					addNonDependency(xvar, v);
				}
			}
		}
		independencies_known[v-1] = true;
		//checker.solver_statistics.time_spent_computing_depscheme += clock()-t;
	}

	bool DependencyManagerUPure::check_pathC(Literal l, const vector<Literal>& lits, size_t num_lits_vec, CRef target) {
		uint32_t num_vars = dqbf.get_max_var();
		uint32_t num_lits = num_vars * 2 + 2;  // was: num_vars * 2

		Variable lvar = var(l);
		bool lqtype = !dqbf.is_var_exists(lvar);
		bool target_qtype = 1 - lqtype;

		vector<bool> reachable(num_lits);
		vector<bool> explored(num_lits);
		std::stack<Literal> landing_literals;
		if (lqtype == 1) { // l is universal
			reachable.assign(num_lits, false);
			explored.assign(num_lits, false);

			for (size_t i = 0; i < num_lits_vec; i++) {
				Literal e = lits[i];
				Variable evar = var(e);
				if (dqbf.is_var_exists(evar)) {
					if (dqbf.contains(lvar, dqbf.depset[evar])) {
						landing_literals.push(~e);
					}
				}
			}
		}
		else {
			reachable.assign(num_lits, true);
		}
		Literal negl = ~l;

		//uint32_t max_target_lits = 2*solver.variable_data_store->countVarsOfTypeRightOf(target_qtype, lvar);
		uint32_t max_target_lits = 2 * dqbf.exivars.size();
		uint32_t target_lits_found = 0;
		while (!landing_literals.empty()) {
			Literal current_lit = landing_literals.top();
			landing_literals.pop();
			int current_lit_idx = toInt(current_lit);
			if (explored[current_lit_idx])
				continue;
			explored[current_lit_idx] = true;

			for (auto occit = dqbf.constraint_database.getOcc(current_lit).begin();
				occit != dqbf.constraint_database.getOcc(current_lit).end();
				occit++) {
				//auto fel_ref = first_entry_literal.find(*occit);
				if (*occit == target) {
					return true;
				}
				Constraint& clause = dqbf.constraint_database.getConstraint(*occit);
				if (clause.isMarked()) {
					continue;
				}
				bool clause_has_posl = false; //we actually flip things here the pure path is in negative u to the negative existential
				for (Literal lit : clause) {
					if (lit == l) {
						// the path is not u-pure
						clause_has_posl = true;
						break;
					}
				}
				if (clause_has_posl)
					continue;
				//first_entry_literal[*occit] = current_lit;
				for (Literal lit : clause) {
					// only explore if lit != current_lit
					// entry and exit literals must be different
					if (lit == current_lit)
						continue;
					if (!explored[toInt(~lit)]) {
						Variable litvar = var(lit);
						int lit_idx = toInt(lit);
						bool litvarqtype = !dqbf.is_var_exists(litvar);
						if (litvarqtype == 0 && dqbf.contains(lvar, dqbf.depset[litvar])) {
							landing_literals.push(~lit);
						}
						if (litvarqtype == target_qtype && dqbf.contains(lvar, dqbf.depset[litvar])) {
							/* lit is validly reached by the current path */
							//std::cout << "can reach (" << dqbf.externalize(l) << ")-->(" << dqbf.externalize(lit) << ")" << std::endl;
							if (!reachable[lit_idx]) {
								reachable[lit_idx] = true;
								target_lits_found++;
							}
						}
					}
				}
				/*
				if (target_lits_found == max_target_lits) {
					landing_literals = {};
					break;
				}
				*/
			}
		}

		//return reachable;


		return false;
	}

	vector<bool> DependencyManagerUPure::getReachable(Literal l) {
		/* TODO optimizations?
		 *
		 * * (?) short-circuit once it is found that everything in the 
		 *	 dependency conflict is a dependency
		 * * (?) possible variant of the above: never run the second 'getReachable'
		 *	 if nothing from the dependency conflict is reachable the first time
		 *	 around (or in general, consider the results of the first run before
		 *	 the second one)
		 */

		uint32_t num_vars = dqbf.get_max_var();
		uint32_t num_lits = num_vars * 2 + 2;  // was: num_vars * 2

		Variable lvar = var(l);
		bool lqtype = !dqbf.is_var_exists(lvar);
		bool target_qtype = 1 - lqtype;

		vector<bool> reachable(num_lits);
		vector<bool> explored(num_lits);
		std::stack<Literal> landing_literals;
		if (lqtype == 1) { // l is universal
			reachable.assign(num_lits, false);
			explored.assign(num_lits, false);
			landing_literals.push(l);
		} else {
			reachable.assign(num_lits, true);
		}

		Literal negl = ~l;

		//uint32_t max_target_lits = 2*solver.variable_data_store->countVarsOfTypeRightOf(target_qtype, lvar);
		uint32_t max_target_lits = 2*dqbf.exivars.size();

		uint32_t target_lits_found = 0;
		while (!landing_literals.empty()) {
			Literal current_lit = landing_literals.top();
			landing_literals.pop();
			int current_lit_idx = toInt(current_lit);
			if (explored[current_lit_idx])
				continue;
			explored[current_lit_idx] = true;

			for (auto occit = dqbf.constraint_database.getOcc(current_lit).begin();
					occit != dqbf.constraint_database.getOcc(current_lit).end();
					occit++) {
				//auto fel_ref = first_entry_literal.find(*occit);
				Constraint& clause = dqbf.constraint_database.getConstraint(*occit);
				if (clause.isMarked()) {
					continue;
				}
				bool clause_has_negl = false;
				for (Literal lit : clause) {
					if (lit == negl) {
						// the path is not u-pure
						clause_has_negl = true;
						break;
					}
				}
				if (clause_has_negl)
					continue;
				//first_entry_literal[*occit] = current_lit;
				for (Literal lit : clause) {
					// only explore if lit != current_lit
					// entry and exit literals must be different
					if (lit == current_lit)
						continue;
					if (!explored[toInt(~lit)]) {
						Variable litvar = var(lit);
						int lit_idx = toInt(lit);
						bool litvarqtype = !dqbf.is_var_exists(litvar);
						if (litvarqtype == 0 && dqbf.contains(lvar, dqbf.depset[litvar])) {
							landing_literals.push(~lit);
						}
						if (litvarqtype == target_qtype && dqbf.contains(lvar, dqbf.depset[litvar])) {
							/* lit is validly reached by the current path */
							//std::cout << "can reach (" << dqbf.externalize(l) << ")-->(" << dqbf.externalize(lit) << ")" << std::endl;
							if (!reachable[lit_idx]) {
								reachable[lit_idx] = true;
								target_lits_found++;
							}
						}
					}
				}
				if (target_lits_found == max_target_lits) {
					/* clear the stack and break out of clause traversal,
					 * ensures a single return statement and RVO
					 */
					landing_literals = {};
					break;
				}
			}
		}

		return reachable;
	}

	void DependencyManagerUPure::addNonDependency(Variable of, Variable on) {
		//checker.statistics.nr_independencies++;
		variable_dependencies[on-1].push_back(of);
	}

}
