-- Execute in db running: sqlite3 db.sqlite3 < commands.sql

-- Auto-generate the models: py manage.py inspectdb [newtable [newtable ...]] [> models.py]
-- To do manually to clean the auto-generated Django model module up:
--   * Rearrange models' order
--   * Make sure each model has one field with primary_key=True
--   * Make sure each ForeignKey and OneToOneField has `on_delete` set to the desired behavior
--   * Remove `managed = False` lines if you wish to allow Django to create, modify, and delete the table
-- Feel free to rename the models, but don't rename db_table values or field names.

