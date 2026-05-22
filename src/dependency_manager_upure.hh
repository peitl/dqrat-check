#ifndef dependency_manager_upure_hh
#define dependency_manager_upure_hh

#include "dependency_manager.hh"
#include <unordered_set>

namespace DQRATCheck {

	class DQBF;

	class DependencyManagerUPure: public DependencyManager {

		public:
			DependencyManagerUPure(DQBF& dqbf);

			bool notDependsOn(Variable of, Variable on) const;
			void getDeps(Variable v);
			void addVariable(bool);
			void notifyStart();
			std::unordered_set<CRef> reachableClauses(Literal l, const std::vector<Literal>& lits) override;

		protected:
			DQBF& dqbf;
			vector<bool> getReachable(Literal l);
			//bool checkDependency(Variable of, Literal lof);
			bool independenciesKnown(Variable of) const;
			bool numIndependencies(Variable of) const;
			void addNonDependency(Variable of, Variable on);

	};

}

#endif
