# Documentation Guidelines

All diagrams for the project documentation are stored in the `images/` folder within the `docs/` directory.  

### Rules for adding diagrams:

1. **Single images folder:**  
   - Do **not** create separate folders for each diagram or module inside `docs/`.  
   - All diagrams go directly into `docs/images/`.

2. **Referencing diagrams:**  
   - Each Markdown file in `docs/` should reference diagrams from the `images/` folder using relative paths.  
   - Example:
     ```markdown
     ![Page Layout](images/storage_engine_page_layout.png)
     ```

3. **File naming convention:**  
   - Include the module or component name in the filename for clarity.  
   - Example:  
     - `storage_engine_page_layout.png`  
     - `wal_log_flow.png`  
     - `index_btree_structure.png`

Following these rules keeps the documentation clean, organized, and easy to navigate for all team members.

