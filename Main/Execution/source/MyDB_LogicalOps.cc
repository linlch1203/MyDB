#ifndef LOG_OP_CC
#define LOG_OP_CC

#include "MyDB_LogicalOps.h"
#include "Aggregate.h"
#include "BPlusSelection.h"
#include "RegularSelection.h"
#include "ScanJoin.h"
#include "SortMergeJoin.h"
#include "MyDB_BufferManager.h"

MyDB_TableReaderWriterPtr LogicalTableScan :: execute (map <string, MyDB_TableReaderWriterPtr> &allTableReaderWriters,
	map <string, MyDB_BPlusTreeReaderWriterPtr> &allBPlusReaderWriters) {

	MyDB_TableReaderWriterPtr inputRW = allTableReaderWriters[inputSpec->getName()];
	if (inputRW == nullptr) {
		if (allBPlusReaderWriters.count(inputSpec->getName())) {
			inputRW = allBPlusReaderWriters[inputSpec->getName()];
		}
	}

	if (inputRW == nullptr) {
		cout << "Error: Input table " << inputSpec->getName() << " not found!\n";
		return nullptr;
	}

	MyDB_BufferManagerPtr myMgr = inputRW->getBufferMgr();
	MyDB_TableReaderWriterPtr outputRW = make_shared <MyDB_TableReaderWriter> (outputSpec, myMgr);
	allTableReaderWriters[outputSpec->getName()] = outputRW;

	MyDB_TableReaderWriterPtr aliasedRW = make_shared <MyDB_TableReaderWriter> (inputSpec, myMgr);

	string pred = "";
	if (selectionPred.size () == 0) {
		pred = "bool[true]";
	} else {
		pred = selectionPred[0]->toString ();
		for (int i = 1; i < selectionPred.size (); i++) {
			pred = "&& (" + pred + ", " + selectionPred[i]->toString () + ")";
		}
	}

	vector <string> projections;
	for (auto &att : outputSpec->getSchema()->getAtts()) {
		projections.push_back("[" + att.first + "]");
	}

	RegularSelection mySel (aliasedRW, outputRW, pred, projections);
	mySel.run ();

	return outputRW;
}

MyDB_TableReaderWriterPtr LogicalJoin :: execute (map <string, MyDB_TableReaderWriterPtr> &allTableReaderWriters,
	map <string, MyDB_BPlusTreeReaderWriterPtr> &allBPlusReaderWriters) {

	MyDB_TableReaderWriterPtr leftRW = leftInputOp->execute(allTableReaderWriters, allBPlusReaderWriters);
	MyDB_TableReaderWriterPtr rightRW = rightInputOp->execute(allTableReaderWriters, allBPlusReaderWriters);

	MyDB_BufferManagerPtr myMgr = leftRW->getBufferMgr();
	MyDB_TableReaderWriterPtr outputRW = make_shared <MyDB_TableReaderWriter> (outputSpec, myMgr);
	allTableReaderWriters[outputSpec->getName()] = outputRW;

	string finalPred = "";
	string leftPred = "";
	string rightPred = "";
	vector <pair <string, string>> equalityChecks;

	for (auto &p : outputSelectionPredicate) {
		string exprStr = p->toString();
		if (finalPred == "") {
			finalPred = exprStr;
		} else {
			finalPred = "&& (" + finalPred + ", " + exprStr + ")";
		}

		bool usesLeft = false;
		bool usesRight = false;

		// Check if uses left
		for (auto &att : leftRW->getTable()->getSchema()->getAtts()) {
			if (exprStr.find("[" + att.first + "]") != string::npos) {
				usesLeft = true;
				break;
			}
		}

		// Check if uses right
		for (auto &att : rightRW->getTable()->getSchema()->getAtts()) {
			if (exprStr.find("[" + att.first + "]") != string::npos) {
				usesRight = true;
				break;
			}
		}

		if (usesLeft && !usesRight) {
			if (leftPred == "") {
				leftPred = exprStr;
			} else {
				leftPred = "&& (" + leftPred + ", " + exprStr + ")";
			}
		} else if (!usesLeft && usesRight) {
			if (rightPred == "") {
				rightPred = exprStr;
			} else {
				rightPred = "&& (" + rightPred + ", " + exprStr + ")";
			}
		} else if (usesLeft && usesRight) {
			if (p->isEq()) {
				string lhs = p->getLHS()->toString();
				string rhs = p->getRHS()->toString();
				
				bool lhsLeft = false;
				for (auto &att : leftRW->getTable()->getSchema()->getAtts()) {
					if (lhs.find("[" + att.first + "]") != string::npos) {
						lhsLeft = true;
						break;
					}
				}
				
				bool rhsLeft = false;
				for (auto &att : leftRW->getTable()->getSchema()->getAtts()) {
					if (rhs.find("[" + att.first + "]") != string::npos) {
						rhsLeft = true;
						break;
					}
				}

				if (lhsLeft && !rhsLeft) {
					equalityChecks.push_back({lhs, rhs});
				} else if (!lhsLeft && rhsLeft) {
					equalityChecks.push_back({rhs, lhs});
				}
			}
		}
	}

	if (leftPred == "") leftPred = "bool[true]";
	if (rightPred == "") rightPred = "bool[true]";
	if (finalPred == "") finalPred = "bool[true]";

	vector <string> projections;
	for (auto &att : outputSpec->getSchema()->getAtts()) {
		projections.push_back("[" + att.first + "]");
	}

	// Decide join type
	int leftPages = leftRW->getNumPages();
	int rightPages = rightRW->getNumPages();
	int bufferPages = myMgr->getNumPages();

	if (min(leftPages, rightPages) > bufferPages / 2) {
		// Sort Merge Join
		pair <string, string> eqCheck;
		if (equalityChecks.size() > 0) eqCheck = equalityChecks[0];
		
		SortMergeJoin myJoin (leftRW, rightRW, outputRW, finalPred, projections, eqCheck, leftPred, rightPred);
		myJoin.run();
	} else {
		// Scan Join
		ScanJoin myJoin (leftRW, rightRW, outputRW, finalPred, projections, equalityChecks, leftPred, rightPred);
		myJoin.run();
	}

	leftRW->getBufferMgr()->killTable(leftRW->getTable());
	rightRW->getBufferMgr()->killTable(rightRW->getTable());

	return outputRW;
}

#endif